#!/usr/bin/env python3
"""Image I/O with essential transformations and base64 encoding."""
import io
import base64

from PIL import Image


__all__ = ['load_image', 'save_image', 'crop_image', 'encode_image_base64']


def encode_image_base64(image: Image.Image, format: str = 'JPEG') -> str:
    """
    Convert a PIL.Image.Image object to base64-encoded string.

    Args:
        image: PIL.Image.Image object
        format: Image format for encoding (default: 'JPEG')

    Returns:
        str: Base64-encoded string representation of the image
    """
    buffered = io.BytesIO()
    image.save(buffered, format=format)
    return base64.b64encode(buffered.getvalue()).decode('utf-8')


def crop_image(image, left, top, right, bottom):
    """
    Crop an image to the specified bounding box.
    
    Args:
        image: PIL.Image.Image object to crop
        left: The x-coordinate of the left edge of the crop box
        top: The y-coordinate of the top edge of the crop box
        right: The x-coordinate of the right edge of the crop box
        bottom: The y-coordinate of the bottom edge of the crop box
        
    Returns:
        PIL.Image.Image: The cropped image
    """
    return image.crop((left, top, right, bottom))


def save_image(image, filename):
    """
    Save a PIL.Image.Image object to the specified filename.
    Args:
        image: PIL.Image.Image object to save
        filename: Path where the image should be saved
    """
    image.save(filename)

    
def load_image(filename, width=None, height=None, grayscale=False, flip_horizontal=False, flip_vertical=False):
    """
    Load an image from the given filename and resize it to the specified dimensions.
    
    Args:
        filename: Path to the image file
        width: Target width in pixels (optional)
        height: Target height in pixels (optional)
        grayscale: Convert to grayscale if True (optional)
        flip_horizontal: Flip the image horizontally if True (optional)
        flip_vertical: Flip the image vertically if True (optional)
        
    Returns:
        PIL.Image.Image: The resized image
    """
    with Image.open(filename) as img:
        # Convert to grayscale if requested
        if grayscale:
            img = img.convert('L')

        # Flip the image if requested
        if flip_horizontal:
            img = img.transpose(Image.Transpose.FLIP_LEFT_RIGHT)
        if flip_vertical:
            img = img.transpose(Image.Transpose.FLIP_TOP_BOTTOM)

        # Resize the image
        if width is not None and height is not None:
            # Resize to exact dimensions
            resized_img = img.resize((width, height))
        elif width is not None:
            # Maintain aspect ratio based on width
            ratio = width / img.width
            new_height = int(img.height * ratio)
            resized_img = img.resize((width, new_height))
        elif height is not None:
            # Maintain aspect ratio based on height
            ratio = height / img.height
            new_width = int(img.width * ratio)
            resized_img = img.resize((new_width, height))
        else:
            # No resizing requested, return a copy of the original image
            resized_img = img.copy()
    
        return resized_img


def main():
    """Image manipulation/testing with CLI argument parsing."""
    import argparse

    parser = argparse.ArgumentParser(description='Load and resize an image')

    parser.add_argument('--image-filename', required=True, 
                        help='Path to the image file')
    parser.add_argument('--image-width', type=int,
                        help='Target width in pixels (optional)')
    parser.add_argument('--image-height', type=int,
                        help='Target height in pixels (optional)')
    parser.add_argument('--image-output-filename',
                        help='Path to save the resized image (optional)')
    parser.add_argument('--grayscale', action='store_true',
                        help='Convert image to grayscale')
    parser.add_argument('--flip-horizontal', action='store_true',
                        help='Flip the image horizontally')
    parser.add_argument('--flip-vertical', action='store_true',
                        help='Flip the image vertically')
    parser.add_argument('--crop-left', type=int,
                        help='Left coordinate for cropping (optional)')
    parser.add_argument('--crop-top', type=int,
                        help='Top coordinate for cropping (optional)')
    parser.add_argument('--crop-right', type=int,
                        help='Right coordinate for cropping (optional)')
    parser.add_argument('--crop-bottom', type=int,
                        help='Bottom coordinate for cropping (optional)')
    parser.add_argument('--verbose', '-v', action='store_true',
                        help='Enable verbose logging output')
    
    args = parser.parse_args()

    # Load and resize the image
    image = load_image(args.image_filename, args.image_width, args.image_height, args.grayscale,
                      flip_horizontal=args.flip_horizontal, flip_vertical=args.flip_vertical)

    log.info(f"Loaded image from '{args.image_filename}'")

    # Crop the image if crop coordinates are provided
    if all([args.crop_left, args.crop_top, args.crop_right, args.crop_bottom]):
        image = crop_image(image, args.crop_left, args.crop_top, args.crop_right, args.crop_bottom)
        log.info(f"Cropped image to ({args.crop_left}, {args.crop_top}, {args.crop_right}, {args.crop_bottom})")

    # Save the image if output filename is provided
    if args.image_output_filename:
        save_image(image, args.image_output_filename)
        log.info(f"Saved resized image to '{args.image_output_filename}'")

    # In a real implementation, you might save or process the image here
    if args.image_width is not None or args.image_height is not None:
        log.info(f"Resized image to {image.size[0]}x{image.size[1]}")
    else:
        log.info(f"Original image size: {image.size[0]}x{image.size[1]}")
    
    # Example: show the image (uncomment if running interactively)
    # image.show()


if __name__ == '__main__':
    main()


