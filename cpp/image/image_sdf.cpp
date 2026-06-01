/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#include <ion/image.h>
#include <ion/cpu_info.h>

#include <math.h>

#ifdef __AVX2__
  #include <immintrin.h>
#endif

#ifdef __SSE2__
  #include <emmintrin.h>
  #include <xmmintrin.h>
#endif


namespace ion::image
{

// vectorized smooth cubic smoothstep: returns values in [0,1] for t in [0,1].
// We'll implement scalar helper (used by scalar path) and vector versions for AVX2/SSE2.
static inline float smoothstep_cubic_scalar(float t) {
    return t <= 0.0f ? 0.0f : (t >= 1.0f ? 1.0f : (t * t * (3.0f - 2.0f * t)));
}

// scalar distance->coverage (0..255) using half width and 1px ramp (same curve used in vector paths)
static inline uint8_t distance_to_coverage_scalar(float dist, float half_width) 
{
    const float edge0 = half_width - 0.5f;
    const float edge1 = half_width + 0.5f;
    const float t = (dist - edge0) / (edge1 - edge0);
    
    if( t <= 0.0f ) 
        return 255u;
    else if( t >= 1.0f ) 
        return 0u;
    
    const float s = smoothstep_cubic_scalar(t);
    return (uint8_t)lroundf((1.0f - s) * 255.0f);
}

// Map coverage (0..255) to palette index range [base .. base+levels-1]
static inline uint8_t coverage_to_index(uint8_t coverage, int base_idx, int levels) 
{
    if( coverage == 0 ) 
        return 0; // treat 0 as background index 0
    
    if( levels <= 1 ) 
        return (uint8_t)base_idx;
    
    const int lev = (coverage * (levels-1) + 127) / 255; // round
    return (uint8_t)(base_idx + lev);
}

// Xiaolin-Wu antialiased line: for each pixel produce coverage 0..255 mapped to palette indices
static void draw_aa_line_single(Image* img, int x0, int y0, int x1, int y1, int base_idx, int levels)
{
    const bool steep = abs(y1 - y0) > abs(x1 - x0);

    if( steep ) { 
        std::swap(x0,y0); 
        std::swap(x1,y1); 
    }

    if( x0 > x1 ) { 
        std::swap(x0,x1); 
        std::swap(y0,y1); 
    }

    const int dx = x1 - x0; 
    const int dy = y1 - y0;

    const float gradient = (dx==0) ? 1.0f : (float)dy / (float)dx;

    for( int x = x0; x <= x1; x++ ) 
    {
        const float y = y0 + gradient * (x - x0);
        const int yint = (int)floor(y);
        const uint8_t cov_top = (uint8_t)roundf((1.0f - (y - yint)) * 255.0f);
        const uint8_t cov_bot = (uint8_t)roundf((y - yint) * 255.0f);

        if( steep ) {
            if( yint < img->width && x < img->height && cov_top ) 
                img->setPixel(yint, x, coverage_to_index(cov_top, base_idx, levels));

            if( yint+1 < img->width && x < img->height && cov_bot ) 
                img->setPixel(yint+1, x, coverage_to_index(cov_bot, base_idx, levels));
        } else {
            if( x < img->width && yint < img->height && cov_top) 
                img->setPixel(x, yint, coverage_to_index(cov_top, base_idx, levels));

            if( x < img->width && yint+1 < img->height && cov_bot) 
                img->setPixel(x, yint+1, coverage_to_index(cov_bot, base_idx, levels));
        }
    }
}

// Xiaolin-Wu antialiased line with integer thickness (>=1)
static void draw_aa_line(Image* img, int x0, int y0, int x1, int y1, int thickness, int base_idx, int levels)
{
    if( thickness <= 1) { 
        draw_aa_line_single(img, x0, y0, x1, y1, base_idx, levels); 
        return; 
    }

    // compute unit normal (perpendicular) to the line (float)
    const float dx = (float)(x1 - x0);
    const float dy = (float)(y1 - y0);
    const float len = sqrtf(dx*dx + dy*dy);

    float nx = 0.0f, ny = 0.0f;

    if( len > 0.0001f ) { 
        nx = -dy / len; 
        ny = dx / len; 
    }

    // center the thickness around the main line. use integer offsets perpendicular.
    const int half = thickness / 2;

    for( int off = -half; off <= half; ++off ) {
        // for even thickness, skip one side bias by shifting by 0.5 to better center
        const float shift = (thickness % 2 == 0) ? (off + 0.5f) : (float)off;
        const int ox = (int)lroundf(nx * shift);
        const int oy = (int)lroundf(ny * shift);
        draw_aa_line_single(img, x0 + ox, y0 + oy, x1 + ox, y1 + oy, base_idx, levels);
    }
}

// Scalar implementation (unchanged semantic)
static void sdf_blit_thick_segment_scalar(Image* img,
                                          float x0, float y0, float x1, float y1,
                                          float thickness, int base_idx, int levels)
{
    if( x0 == x1 && y0 == y1 ) 
        return;

    const float half = thickness * 0.5f;

    const int xmin = ion::max(0, (int)floorf(ion::min(x0,x1) - half - 1.0f));
    const int xmax = ion::min(img->width - 1, (int)ceilf(ion::max(x0,x1) + half + 1.0f));
    const int ymin = ion::max(0, (int)floorf(ion::min(y0,y1) - half - 1.0f));
    const int ymax = ion::min(img->height - 1, (int)ceilf(ion::max(y0,y1) + half + 1.0f));

    const float sx = x1 - x0;
    const float sy = y1 - y0;

    const float seg_len2 = sx*sx + sy*sy;
    const bool degenerate = seg_len2 < 1e-8f;

    for( int y = ymin; y <= ymax; y++ ) 
    {
        const float py = (float)y + 0.5f;

        for( int x = xmin; x <= xmax; y++ ) 
        {
            const float px = (float)x + 0.5f;
            float dist;

            if (degenerate) {
                const float dx = px - x0;
                const float dy = py - y0;
                dist = sqrtf(dx*dx + dy*dy);
            } 
            else {
                const float vx = px - x0;
                const float vy = py - y0;
                const float t = (vx * sx + vy * sy) / seg_len2;

                if( t < 0.0f ) { 
                    const float dx = px - x0;
                    const float dy = py - y0; 
                    dist = sqrtf(dx*dx + dy*dy); 
                }
                else if( t > 1.0f ) { 
                    const float dx = px - x1;
                    const float dy = py - y1; 
                    dist = sqrtf(dx*dx + dy*dy); 
                }
                else { 
                    const float projx = x0 + t * sx;
                    const float projy = y0 + t * sy; 
                    const float dx = px - projx;
                    const float dy = py - projy; 
                    dist = sqrtf(dx*dx + dy*dy); 
                }
            }

            if( dist > half + 1.0f ) 
                continue;

            const uint8_t cov = distance_to_coverage_scalar(dist, half);
            
            if( !cov ) 
                continue;

            const uint8_t idx = coverage_to_index(cov, base_idx, levels);

            img->setPixel(x, y, idx);
        }
    }
}

#ifdef __SSE2__
// SSE2 vector helpers: compute cubic smoothstep on __m128, convert to coverage bytes (0..255) in integer vector
static inline void sse_compute_cov_4(const __m128 &distv, float half, uint8_t out_cov[4]) 
{
    const __m128 edge0 = _mm_set1_ps(half - 0.5f);
    const __m128 edge1 = _mm_set1_ps(half + 0.5f);
    const __m128 denom = _mm_sub_ps(edge1, edge0); // = 1.0f

    // t = (dist - edge0) / denom
    __m128 t = _mm_div_ps(_mm_sub_ps(distv, edge0), denom);

    // clamp t to [0,1]
    __m128 zeros = _mm_set1_ps(0.0f);
    __m128 ones  = _mm_set1_ps(1.0f);
    __m128 tcl = _mm_max_ps(zeros, _mm_min_ps(ones, t));

    // cubic smoothstep: s = t*t*(3 - 2*t)
    __m128 t2 = _mm_mul_ps(tcl, tcl);
    __m128 s = _mm_mul_ps(t2, _mm_sub_ps(_mm_set1_ps(3.0f), _mm_mul_ps(_mm_set1_ps(2.0f), tcl)));

    // cov_f = (1 - s) * 255.0f
    __m128 covf = _mm_mul_ps(_mm_sub_ps(_mm_set1_ps(1.0f), s), _mm_set1_ps(255.0f));

    // For dist <= edge0 => 255; for dist >= edge1 => 0 (clamping above handles)
    // convert to int
    __m128i covi = _mm_cvtps_epi32(covf); // round toward zero; acceptable

    // store to out_cov
    alignas(16) int tmp[4];
    _mm_store_si128((__m128i*)tmp, covi);

    for( int i=0; i<4; i++) {
        int v = tmp[i];
        if( v < 0 ) v = 0;
        if( v > 255 ) v = 255;
        out_cov[i] = (uint8_t)v;
    }
}
#endif

#ifdef __AVX2__
// AVX2 vector helpers for 8 lanes
static inline void avx2_compute_cov_8(const __m256 &distv, float half, uint8_t out_cov[8]) 
{
    const __m256 edge0 = _mm256_set1_ps(half - 0.5f);
    const __m256 edge1 = _mm256_set1_ps(half + 0.5f);
    const __m256 denom = _mm256_sub_ps(edge1, edge0); // 1.0f

    __m256 t = _mm256_div_ps(_mm256_sub_ps(distv, edge0), denom);
    __m256 zeros = _mm256_set1_ps(0.0f), ones = _mm256_set1_ps(1.0f);
    __m256 tcl = _mm256_max_ps(zeros, _mm256_min_ps(ones, t));
    __m256 t2 = _mm256_mul_ps(tcl, tcl);
    __m256 s = _mm256_mul_ps(t2, _mm256_sub_ps(_mm256_set1_ps(3.0f), _mm256_mul_ps(_mm256_set1_ps(2.0f), tcl)));
    __m256 covf = _mm256_mul_ps(_mm256_sub_ps(_mm256_set1_ps(1.0f), s), _mm256_set1_ps(255.0f));

    // convert to ints
    __m256i covi = _mm256_cvtps_epi32(covf);
    alignas(32) int tmp[8];
    _mm256_store_si256((__m256i*)tmp, covi);
    
    for( int i=0; i<8; i++) {
        int v = tmp[i];
        if( v < 0 ) v = 0;
        if( v > 255 ) v = 255;
        out_cov[i] = (uint8_t)v;
    }
}
#endif

// AVX2 implementation: vectorized distance compute for 8 lanes, vectorized coverage conversion, batched conditional writes.
// Still writes per-lane when mask indicates visible; this is efficient because heavy math is vectorized.
static void sdf_blit_thick_segment_avx2(Image* img,
                                        float x0, float y0, float x1, float y1,
                                        float thickness, int base_idx, int levels)
{
#ifndef __AVX2__
    sdf_blit_thick_segment_scalar(img, x0, y0, x1, y1, thickness, base_idx, levels);
    return;
#else
    if( x0==x1 && y0==y1 ) 
        return;
    
    const float half = thickness * 0.5f;

    const int xmin = ion::max(0, (int)floorf(ion::min(x0,x1) - half - 1.0f));
    const int xmax = ion::min(img->width - 1, (int)ceilf(ion::max(x0,x1) + half + 1.0f));
    const int ymin = ion::max(0, (int)floorf(ion::min(y0,y1) - half - 1.0f));
    const int ymax = ion::min(img->height - 1, (int)ceilf(ion::max(y0,y1) + half + 1.0f));

    const float sx = x1 - x0;
    const float sy = y1 - y0;
    const float seg_len2 = sx*sx + sy*sy;
    const bool degenerate = seg_len2 < 1e-8f;

    const int V = 8;

    for( int y = ymin; y <= ymax; y++) 
    {
        const float py = (float)y + 0.5f;
        int x = xmin;

        for( ; x <= xmax - (V-1); x += V ) {
            // build px vector (lane 0 = x, lane 7 = x+7) to match store order used in compute function
            __m256 px = _mm256_set_ps(
                (float)(x+7)+0.5f,(float)(x+6)+0.5f,(float)(x+5)+0.5f,(float)(x+4)+0.5f,
                (float)(x+3)+0.5f,(float)(x+2)+0.5f,(float)(x+1)+0.5f,(float)(x+0)+0.5f);
            __m256 pyv = _mm256_set1_ps(py);
            alignas(32) float dist_buf[V];
            
            if( degenerate ) {
                __m256 dx = _mm256_sub_ps(px, _mm256_set1_ps(x0));
                __m256 dy = _mm256_sub_ps(pyv, _mm256_set1_ps(y0));
                __m256 d2 = _mm256_add_ps(_mm256_mul_ps(dx,dx), _mm256_mul_ps(dy,dy));
                __m256 d = _mm256_sqrt_ps(d2);
                _mm256_storeu_ps(dist_buf, d);
            } else {
                __m256 sxv = _mm256_set1_ps(sx), syv = _mm256_set1_ps(sy);
                __m256 len2v = _mm256_set1_ps(seg_len2);
                __m256 vx = _mm256_sub_ps(px, _mm256_set1_ps(x0));
                __m256 vy = _mm256_sub_ps(pyv, _mm256_set1_ps(y0));
                __m256 num = _mm256_add_ps(_mm256_mul_ps(vx,sxv), _mm256_mul_ps(vy,syv));
                __m256 t = _mm256_div_ps(num, len2v);
                // clamp t to [0,1]
                t = _mm256_max_ps(_mm256_set1_ps(0.0f), _mm256_min_ps(_mm256_set1_ps(1.0f), t));
                __m256 projx = _mm256_add_ps(_mm256_set1_ps(x0), _mm256_mul_ps(t, sxv));
                __m256 projy = _mm256_add_ps(_mm256_set1_ps(y0), _mm256_mul_ps(t, syv));
                __m256 dx = _mm256_sub_ps(px, projx);
                __m256 dy = _mm256_sub_ps(pyv, projy);
                __m256 d2 = _mm256_add_ps(_mm256_mul_ps(dx,dx), _mm256_mul_ps(dy,dy));
                __m256 d = _mm256_sqrt_ps(d2);
                _mm256_storeu_ps(dist_buf, d);
            }

            uint8_t covs[V];
            avx2_compute_cov_8(_mm256_loadu_ps(dist_buf), half, covs);

            // map coverage -> palette index vectorized-ish: lev = (cov*(levels-1)+127)/255
            for( int i=0; i<V; i++) {
                const uint8_t cov = covs[i];
                if( cov == 0 ) continue;
                const int lev = (cov * (levels - 1) + 127) / 255;
                const uint8_t idx = (uint8_t)(base_idx + lev);
                img->setPixel(x + i, y, idx);
            }
        }

        // tail
        for( ; x <= xmax; x++ ) {
            const float pxs = (float)x + 0.5f, pys = py;
            float dist;

            if( degenerate ) { 
                const float dx = pxs - x0;
                const float dy = pys - y0; 
                dist = sqrtf(dx*dx + dy*dy); 
            }
            else {
                const float vx = pxs - x0;
                const float vy = pys - y0;
                const float t = (vx * sx + vy * sy) / seg_len2;

                if( t < 0.0f ) { 
                    const float dx = pxs - x0;
                    const float dy = pys - y0; 
                    dist = sqrtf(dx*dx + dy*dy); 
                }
                else if( t > 1.0f ) { 
                    const float dx = pxs - x1;
                    const float dy = pys - y1; 
                    dist = sqrtf(dx*dx + dy*dy); 
                }
                else { 
                    const float projx = x0 + t * sx;
                    const float projy = y0 + t * sy; 
                    const float dx = pxs - projx;
                    const float dy = pys - projy; 
                    dist = sqrtf(dx*dx + dy*dy); 
                }
            }

            if( dist > half + 1.0f ) 
                continue;

            const uint8_t cov = distance_to_coverage_scalar(dist, half);

            if( !cov ) 
                continue;

            const uint8_t idx = coverage_to_index(cov, base_idx, levels);

            img->setPixel(x, y, idx);
        }
    }
#endif
}

// SSE2 implementation similar to AVX2 but for 4 lanes
static void sdf_blit_thick_segment_sse2(Image* img,
                                        int x0, int y0, int x1, int y1,
                                        float thickness, int base_idx, int levels)
{
#ifndef __SSE2__
    sdf_blit_thick_segment_scalar(img, x0,y0,x1,y1,thickness,base_idx,levels);
    return;
#else
    if( x0==x1 && y0==y1 ) 
        return;
    
    const float half = thickness * 0.5f;

    const int xmin = ion::max(0, (int)floorf(ion::min(x0,x1) - half - 1.0f));
    const int xmax = ion::min(img->width - 1, (int)ceilf(ion::max(x0,x1) + half + 1.0f));
    const int ymin = ion::max(0, (int)floorf(ion::min(y0,y1) - half - 1.0f));
    const int ymax = ion::min(img->height - 1, (int)ceilf(ion::max(y0,y1) + half + 1.0f));

    const float sx = x1 - x0;
    const float sy = y1 - y0;
    const float seg_len2 = sx*sx + sy*sy;
    const bool degenerate = seg_len2 < 1e-8f;

    const int V = 4;

    for( int y = ymin; y <= ymax; y++) 
    {
        const float py = (float)y + 0.5f;
        int x = xmin;

        for( ; x <= xmax - (V-1); x += V ) 
        {
            __m128 px = _mm_set_ps((float)(x+3)+0.5f,(float)(x+2)+0.5f,(float)(x+1)+0.5f,(float)(x+0)+0.5f);
            __m128 pyv = _mm_set1_ps(py);
        
            float dist_buf[V];
        
            if (degenerate) {
                __m128 dx = _mm_sub_ps(px, _mm_set1_ps(x0));
                __m128 dy = _mm_sub_ps(pyv, _mm_set1_ps(y0));
                __m128 d2 = _mm_add_ps(_mm_mul_ps(dx,dx), _mm_mul_ps(dy,dy));
                __m128 d = _mm_sqrt_ps(d2);
                _mm_storeu_ps(dist_buf, d);
            } else {
                __m128 sxv = _mm_set1_ps(sx), syv = _mm_set1_ps(sy);
                __m128 len2v = _mm_set1_ps(seg_len2);
                __m128 vx = _mm_sub_ps(px, _mm_set1_ps(x0));
                __m128 vy = _mm_sub_ps(pyv, _mm_set1_ps(y0));
                __m128 num = _mm_add_ps(_mm_mul_ps(vx,sxv), _mm_mul_ps(vy,syv));
                __m128 t = _mm_div_ps(num, len2v);
                t = _mm_max_ps(_mm_set1_ps(0.0f), _mm_min_ps(_mm_set1_ps(1.0f), t));
                __m128 projx = _mm_add_ps(_mm_set1_ps(x0), _mm_mul_ps(t, sxv));
                __m128 projy = _mm_add_ps(_mm_set1_ps(y0), _mm_mul_ps(t, syv));
                __m128 dx = _mm_sub_ps(px, projx);
                __m128 dy = _mm_sub_ps(pyv, projy);
                __m128 d2 = _mm_add_ps(_mm_mul_ps(dx,dx), _mm_mul_ps(dy,dy));
                __m128 d = _mm_sqrt_ps(d2);
                _mm_storeu_ps(dist_buf, d);
            }

            uint8_t covs[V];
            sse_compute_cov_4(_mm_loadu_ps(dist_buf), half, covs);

            for( int i=0; i<V; i++) {
                const uint8_t cov = covs[i];
                if( cov == 0 ) continue;
                const int lev = (cov * (levels - 1) + 127) / 255;
                const uint8_t idx = (uint8_t)(base_idx + lev);
                img->setPixel(x + i, y, idx);
            }
        }

        for( ; x <= xmax; x++ ) 
        {
            const float pxs = (float)x + 0.5f, pys = py;
            float dist;

            if( degenerate ) { 
                const float dx = pxs - x0;
                const float dy = pys - y0; 
                dist = sqrtf(dx*dx + dy*dy); 
            }
            else {
                const float vx = pxs - x0;
                const float vy = pys - y0;
                const float t = (vx * sx + vy * sy) / seg_len2;

                if( t < 0.0f ) { 
                    const float dx = pxs - x0;
                    const float dy = pys - y0; 
                    dist = sqrtf(dx*dx + dy*dy); 
                }
                else if( t > 1.0f ) { 
                    const float dx = pxs - x1;
                    const float dy = pys - y1; 
                    dist = sqrtf(dx*dx + dy*dy); 
                }
                else { 
                    const float projx = x0 + t * sx;
                    const float projy = y0 + t * sy; 
                    const float dx = pxs - projx;
                    const float dy = pys - projy; 
                    dist = sqrtf(dx*dx + dy*dy); 
                }
            }

            if( dist > half + 1.0f ) 
                continue;

            const uint8_t cov = distance_to_coverage_scalar(dist, half);

            if( !cov ) 
                continue;

            const uint8_t idx = coverage_to_index(cov, base_idx, levels);

            img->setPixel(x, y, idx);
        }
    }
#endif
}

// Public dispatcher: picks AVX2 if available, SSE2 if available, or scalar
void Image::line(int x0, int y0, int x1, int y1, float thickness,
                 uint8_t color_index, uint8_t levels)
{
    /*if( thickness < 4 ) {
        draw_aa_line(this,x0,y0,x1,y1,thickness,color_index,levels);
        return;
    }*/

#ifdef __AVX2__
    if( cpu_has_avx2() ) { 
        sdf_blit_thick_segment_avx2(this,x0,y0,x1,y1,thickness,color_index,levels); 
        return; 
    }
#endif

#ifdef __SSE2__
    if( cpu_has_sse2() ) { 
        sdf_blit_thick_segment_sse2(this,x0,y0,x1,y1,thickness,color_index,levels); 
        return; 
    }
#endif

    sdf_blit_thick_segment_scalar(this,x0,y0,x1,y1,thickness,color_index,levels);
}

} // namespace ion



