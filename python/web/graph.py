#!/usr/bin/env python3
""" 
GraphViz DOT file graph renderer with SVG + HTML export.

This module uses PyDOT for interfacing with GraphViz, and can be invoked 
either from command-line or via the exposed `render_dot_graph()` function.  

Example CLI usage:

  python -m ion.web.graph --input diagram.dot --output diagram.svg --format svg
  python -m ion.web.graph --input diagram.dot --output diagram.html --format html

The layout engine can be changed with --layout (e.g. 'dot', 'neato', ect.)
"""
from __future__ import annotations

import sys
import math
import pydot
import warnings
import subprocess

from pathlib import Path
from typing import Literal
from jsonargparse import CLI

from graphviz import Digraph as _Digraph
from dataclasses import dataclass, field, replace, InitVar
from ion import BBox, NamedDict, logging, pformat, unpack_padding
from ion.web import svg_add_layers, svg_interpolate_curve


__all__ = [
    'Node', 'Edge', 'Cluster', 'Digraph', 'GridLayout',
    'load_graph', 'test_graph', 'render_graph',
]


@dataclass
class Node:
    """
    Node base structure for leafs and parent clusters, containing
    local and global coordinates, placement references, styles, ect.

    Attributes:
        name: Unique node identifier.
        label: Display label.
        align: Alignement constraints (e.g. 'center-below')
        after: Reference node to place to the right of.
        below: Reference node to place this node below.
        fill: Bounding shape fill color.
        stroke: Bounding shape stroke line color.
        style: Initial dict that gets applied to other attributes.
        shape: Shape from https://graphviz.org/doc/info/shapes.html
        width: If left unset, expands based on contents (default is 0.75)
        height: If left unset, expands based on contents (default is 0.5)
        x: Local x-coordinate relative to the parent cluster.
        y: Local y-coordinate relative to the parent cluster.
        px: Global x-coordinate (available upon layout)
        py: Global y-coordinate (available upon layout)
    """
    name: str
    label: str | None = None

    # layout
    align: str = None
    after: str = None
    below: str = None

    # styles
    fill: str = '#ffffff'
    stroke: str = '#374151'
    style: InitVar[dict] = {}
    shape: str = 'box'
    rounded: bool = True
    bold: bool = False
    font: str = 'Helvetica'
    font_size: float = None

    # sizing
    width: float = None
    height: float = None
    margin: dict = field(default_factory=dict)
    padding: dict = field(default_factory=dict)

    # coords
    x: float = 0.0 
    y: float = 0.0
    px: float = None
    py: float = None

    def __post_init__(self, style: dict) -> None:
        """Post-initalization attribute validation."""
        if self.label is None: self.label = self.name
        for k,v in style.items(): setattr(self, k, v)
        self.padding = NamedDict(self.padding)
        self.margin = NamedDict(self.margin)
  
        def init_pad(pad, x=0, y=0, t=None):
            """Init padding/margin dicts"""
            if t is None: t = y

            pad.setdefault('top', pad.get('y', t))
            pad.setdefault('x', x)
            pad.setdefault('y', y)
            pad.setdefault('left', pad.x)
            pad.setdefault('right', pad.x)
            pad.setdefault('bottom', pad.y)
    
            for k,v in pad.items():
                if isinstance(v, str):
                    pad[k] = pad[v]

        # init spacing
        if self.cluster:
            init_pad(self.padding, x=0.20, y=0.18, t=0.5) # 0.75
        else:
            init_pad(self.padding, x=0.14, y=0.18)
            
        init_pad(self.margin, x=0.2, y=0.1)

        # default font sizes
        if self.font_size is None:
            self.font_size = 12.0 if self.cluster else 10.0

        # placement references
        if self.align:
            if isinstance(self.align, str):
                self.align = self.align.replace('_', '-')
                self.align = self.align.split('-')

            for tok in self.align:
                if tok == 'below': self.below = True
                elif tok == 'after': self.after = True
                #else: self.align = tok

    @property
    def cluster(self) -> bool:
        """Determine if this node is a cluster."""
        return isinstance(self, Cluster)

    @property
    def size(self) -> tuple[float, float]:
        """Returns dimensions as (width, height)"""
        return self.width, self.height

    @property
    def local_pos(self) -> tuple[float, float]:
        """Returns location in local coordinate space."""
        return self.x, self.y

    @property
    def local_bbox(self) -> BBox:
        """Returns bounding box in local coordinate space."""
        return BBox(self.x, self.y, self.x + self.width, self.y + self.height)

    @property
    def global_pos(self) -> tuple[float, float]:
        """Returns location in global layout coordinates."""
        return self.px, self.py

    @property
    def global_bbox(self) -> BBox:
        """Returns bounding box in local coordinate space."""
        return BBox(self.px, self.py, self.px + self.width, self.py - self.height)

    @property
    def placed(self) -> bool:
        """Returns true if the node has had layout applied."""
        return (self.px is not None) and (self.py is not None)

    @property
    def styles(self) -> str:
        """
        Returns Graphviz style string from attributes.
        @see https://graphviz.org/docs/attr-types/style
        """
        styles = ['filled']
        if self.rounded: styles.append('rounded')
        if self.bold: styles.append('bold')
        return ','.join(styles)


@dataclass
class Edge:
    """
    A semantic edge between two node names, with properties for controlling
    the line style along with straight, curved, or ortho connectors.

    Attributes:
        src: Source node name.
        dst: Destination node name.
        label: Edge label.
        stroke: Edge line color.
        dashed: Whether the edge is dashed.
        radius: for curved lines (either float or tuple(rx,ry))
        ortho: 'auto', 'horizontal', 'vertical' for initial direction,
               and optional offset factor if specified as tuple(axis, offset)
               with offset scale [0,1] between points (0.5 being the midpoint)
    """
    src: str
    dst: str
    label: str = ''
    stroke: str = '#374151'
    dashed: bool = False
    radius: float = 0.0
    ortho: str = None

    def __post_init__(self) -> None:
        if self.ortho:
            if isinstance(self.ortho, str):
                self.ortho = (self.ortho, None)
            elif isinstance(self.ortho, bool):
                self.ortho = ('auto', None)
            elif isinstance(self.ortho, (tuple, list, set)):
                if len(self.ortho) != 2 or not isinstance(self.ortho[0], str) or not isinstance(self.ortho[1], (int, float)):
                    raise ValueError(f"Unrecognized format of ortho attribute for edge '{self.src} -> {self.dst}' ({self.ortho})")
            else:
                raise TypeError(f"Unsupported type of ortho attribute for edge '{self.src} -> {self.dst}' with ortho={self.ortho} (was type {type(self.ortho)}, expected str or tuple)")

            axis = ['auto', 'horizontal', 'vertical']

            if self.ortho[0] == 'none':
                self.ortho = None
            elif self.ortho[0] not in axis:
                raise ValueError(f"Unrecognized ortho axis specified for edge '{edge.src} -> {edge.dst}' ({edge.ortho} - expected axis={axis})")

            if self.ortho[1] is None: # default to midpoint offset
                self.ortho = (self.ortho[0], 0.5) 

    @property
    def styles(self):
        """Returns Graphviz style from [https://graphviz.org/docs/attr-types/style]"""
        return 'dashed' if self.dashed else 'solid'


@dataclass
class Cluster(Node):
    """
    A grouped subgraph containing nodes and/or nested sub-clusters.

    Attributes:
        name: Unique cluster identifier.
        label: Display label.
        fill: Fill color.
        nodes: Child nodes and sub-clusters.
        x: Grid x-coordinate relative to the parent cluster.
        y: Grid y-coordinate relative to the parent cluster.
        px: Global x-coordinate upon placement (in inches)
        py: Global y-coordinate upon placement (in inches)
    """
    nodes: list[Node] = field(default_factory=list)
    edges: list[Edge] = field(default_factory=list)

    def build_graph(self):
        """Construct graph instance with this cluster as root"""
        return Digraph('G', root=self)

    def find_node(self, name: str, recursive=True, required=False) -> Node:
        """Recursively searches for a node within the cluster"""
        for node in self.nodes:
            if node.name == name:
                return node
            if node.cluster and recursive:
                found = node.find_node(name)
                if found: return found
        if required:
            raise ValueError(f"Couldn't find node '{name}' {'under'
                             if recursive else 'in'} {self.name}")

        return None


def POS(x: float=0.0, y: float=0.0, dpi: float=72.0):
    """Constructs the 'pos' string provided to Graphviz."""
    return f"{x * dpi},{y * dpi}!"


#################
## Grid Layout
#################
class GridLayout:
    """
    Resolve local grid coordinates into absolute global positions,
    applying margins + padding, relative placement references,
    and alignment constraints while determining node bounds.
    """
    def __init__(self, node: Node):
        self.layout(node)

    def layout(self, node: Node, parent: Cluster=None) -> None:
        """Apply local + global layout for nested nodes."""
        self.root = node

        # (x,y) -> (px,py)
        self.local_layout(node)
        self.global_layout(node)

        # log bounding tree
        def gather(node: Node):
            if not node.cluster:
                return node.global_bbox
            else:
                return {node.name: node.global_bbox} | \
                    {x.name: gather(x) for x in node.nodes}

        log.info(f"Global layout bounds for '{node.name}' graph:\n\n{pformat(gather(node))}\n")

    def local_layout(self, node: Node, parent: Cluster=None) -> None:
        """Apply auto-layout within the local top-down coordinate space."""
        if node.cluster:
            for child in node.nodes:
                self.local_layout(child, node)

        if not node.width or not node.height:
            node.width, node.height = self.resolve_size(node)
            log.debug(f"Resolved size '{node.name}' {node.size}")

        for dir in ('after', 'below'):
            ref = getattr(node, dir, None)

            # lookup references
            if isinstance(ref, bool):
                if parent is None: idx = None
                else: idx = parent.nodes.index(node)
                if not ref or not idx: ref = None 
                else: ref = parent.nodes[idx-1].name
                setattr(node, dir, ref)

            if not ref: 
                continue

            peer = self.root.find_node(ref, required=True)

            # relative placement
            if dir == 'after':
                node.x = peer.x + peer.width + peer.margin.right + node.margin.left
                if not node.y: node.y = peer.y
            elif dir == 'below':
                node.y = peer.y + peer.height + peer.margin.bottom + node.margin.top
                if not node.x and node.align != 'center': node.x = peer.x

            log.debug(f"Placement ref '{node.name}' {dir} '{peer.name}' "
                    f"{peer.local_bbox} -> ({node.x:.1f}, {node.y:.1f})")

    def global_layout(self, node: Node, parent: Cluster=None):
        """Promote local layout from relative to absolute global coordinates."""
        self.align_node(node, parent)

        if parent:
            ox = parent.px + parent.padding.left
            oy = parent.py - parent.padding.top
        else:
            ox = oy = 0.0

        node.px = ox + node.x
        node.py = oy - node.y

        if not node.cluster:
            node.px += node.width / 2
            node.py -= node.height / 2
            return

        for child in node.nodes:
            self.global_layout(child, node)

    def align_node(self, node: Node, parent: Cluster=None):
        """Adjust centering relative to parent or peers."""
        if not parent or not node.align or not 'center' in node.align:
            return

        def align_peer(name):
            peer = parent.find_node(name, required=True)
            node.x = peer.x + (peer.width - node.width) / 2.0

        for ref in node.align:
            if ref not in ['center', 'after', 'below', 'parent', 'owner']:
                return align_peer(ref)

        if 'parent' in node.align or 'owner' in node.align:
            dirs = ()
        else:
            dirs = ('after', 'below')

        for dir in dirs:
            ref = getattr(node, dir, None)
            if not ref: continue
            return align_peer(ref)

        center = parent.width - parent.padding.left - parent.padding.right
        node.x = (center - node.width) / 2.0 

    @staticmethod
    def resolve_size(node: Node) -> BBox:
        """Renders a node in a temporary graph to resolve its size."""
        if not node.cluster:
            graph = Digraph('G', engine='neato')
            graph.add_node(node)
            plain = graph.render_plain()
            boxes = graph.parse_plain_nodes(plain)
            return boxes.get(node.name).size

        # cluster bounds expanded from subnodes
        for idx, child in enumerate(node.nodes):
            if not idx: bbox = child.local_bbox
            else: bbox = bbox.union(child.local_bbox)

        return (bbox.width + node.padding.left + node.padding.right,
                bbox.height + node.padding.top + node.padding.bottom)


####################
## Graph Renderer
####################
class Digraph(_Digraph):
    """
    Graphviz emitter for positioned grid graph specs.
    @see `test_cluster()` for an example definition.
    """
    def __init__(self, *args, **kwargs) -> None:
        """Initialize a neato-based Graphviz digraph."""
        kwargs.setdefault('engine', 'neato')
        self.root = kwargs.pop('root', None)
        self.padding = kwargs.pop('padding', (0,0))
        super().__init__(*args, **kwargs)

        # apply default config
        self.attr(
            pad=f"{self.padding[0]},{self.padding[1]}",
            compound='true',
            overlap='true',
            splines='line', #'polyline', 'ortho', 'curved'
            bgcolor='transparent',
            outputorder='edgesfirst',
        )

        self.edge_attr.update(
            dir='forward',
            arrowsize='0.8',
            penwidth='1.3',
            constraint='false',
        )

        self.invis_attr = dict(
            style='invis',
            shape='point', 
            width='0.0', 
            height='0.0',
            label='',
            pin='true',
        )

        if self.root is not None:
            self.add_tree(self.root)

    def add_node(self, node: Node, graph: Digraph=None) -> Node:
        """Add a node to the graph prior to rendering."""
        graph = graph or self
        attrs = dict(
            shape=node.shape,
            style=node.styles,
            color=node.stroke,
            fillcolor=node.fill,
            fontname=node.font,
            fontsize=str(node.font_size),
            margin=f'{node.padding.x},{node.padding.y}', # label margin
            pos=POS(*(node.global_pos if node.placed else node.local_pos)),
            pin='true',
        )

        if node.width: attrs['width'] = str(node.width)
        if node.height: attrs['height'] = str(node.height)
        if node.width or node.height: 
            attrs['fixedsize'] = 'true' # 'shape' for label overflow

        graph.node(node.name, node.label, **attrs)
        return node

    def add_edge(self, edge: Edge, graph: Digraph=None) -> Edge:
        """
        Add a semantic edge between nodes.  Supports per-edge configuration of spline mode
        via the `radius` and `ortho` attributes for mixing line rendering modes within a graph.
        """
        graph = graph or self
        attrs = {
            'dir': 'forward',
            'arrowsize': '0.8',
            'penwidth': '1.3',
            'constraint': 'false',
            'color': edge.stroke,
            'style': edge.styles,
        }

        if edge.label:
            attrs['label'] = edge.label

        # lookup src and dst nodes
        src = self.root.find_node(edge.src)
        dst = self.root.find_node(edge.dst)

        if not src or not dst:
            raise ValueError(f"Could not find {'src' if not src else 'dst'} node for edge '{edge.src} -> {edge.dst}'")

        # add invisible control points for curved and ortho modes
        # to form interpolated line segments that appear continuous
        if edge.radius:
            seg_names = [edge.src]
            seg_interp = 0.1

            while seg_interp < 0.95:
                seg_name = f'__curve_{edge.src}_{edge.dst}_{seg_interp}'
                cx, cy = svg_interpolate_curve(src.px, src.py, dst.px, dst.py, 
                                               seg_interp, edge.radius)

                graph.node(seg_name, pos=POS(cx,cy), **self.invis_attr)
                graph.edge(seg_names[-1], seg_name, dir='none', constraint='false',
                           color=edge.stroke, style=edge.styles, penwidth='1.3')

                seg_interp += 0.05
                seg_names.append(seg_name)

            graph.edge(seg_names[-1], edge.dst, **attrs)

        elif edge.ortho:
            # stepwise 3-line connectors with 'auto', 'horizontal', or 'vertical' initial axis
            # if the initial axis is 'auto', direction will be selected from the slope
            # offset is a scaling factor in terms of the position delta (0.5 being the midpoint)
            axis, offset = edge.ortho
            
            x1 = src.px + ((dst.px - src.px) * offset)
            y1 = src.py + ((dst.py - src.py) * offset)

            if axis == 'auto':
                axis = 'horizontal' if (abs(dst.px - src.px) >= abs(dst.py - src.py)) else 'vertical'

            if axis == 'horizontal':
                b1_pos = POS(x1, src.py)
                b2_pos = POS(x1, dst.py)
            elif axis == 'vertical':
                b1_pos = POS(src.px, y1)
                b2_pos = POS(dst.px, y1)
            else:
                raise ValueError(f"Unrecognized ortho axis specified for edge '{edge.src} -> {edge.dst}' ({edge.ortho})")

            log.debug(f"Adding ortho line connector for edge '{edge.src} -> {edge.dst}'\n\n{
                pformat(dict(axis=axis, offset=offset, src=(src.px, src.py), pt1=b1_pos, pt2=b2_pos, dst=(dst.px, dst.py)))}\n")

            b1 = f"__ortho_{edge.src}_{edge.dst}_1"
            b2 = f"__ortho_{edge.src}_{edge.dst}_2"

            ortho_edge_attrs = attrs | dict(dir='none', label='')

            graph.node(b1, pos=b1_pos, **self.invis_attr)
            graph.node(b2, pos=b2_pos, **self.invis_attr)

            graph.edge(edge.src, b1, **ortho_edge_attrs)
            graph.edge(b1, b2, **ortho_edge_attrs)
            graph.edge(b2, edge.dst, **attrs)
        else:
            graph.edge(edge.src, edge.dst, **attrs) # standard lines

        return edge

    def add_cluster(self, cluster: Cluster, graph: Digraph=None, edges: bool=True, anchors: bool=True) -> Cluster:
        """Add a cluster to the graph and its children, edges, and anchors."""
        with (graph or self).subgraph(name=f"cluster_{cluster.name}") as sg:
            if anchors: # invisible node anchor points
                cluster.anchors = NamedDict(
                    min=cluster.global_bbox.min, 
                    max=cluster.global_bbox.max
                )
                    
                for key, pt in cluster.anchors.items():
                    sg.node(f"__cluster_anchor_{key}_{cluster.name}", 
                            pos=POS(*pt), **self.invis_attr)
                            #width='0.1', height='0.1', shape='point', 
                            #fillcolor=cluster.fill, pin='true', label='')

            # add child nodes + subclusters
            for child in cluster.nodes:
                if isinstance(child, Cluster):
                    self.add_cluster(child, graph=sg, edges=edges)
                elif isinstance(child, Node):
                    self.add_node(child, graph=sg) 

            if edges:
                for edge in cluster.edges:
                    self.add_edge(edge)

        return cluster

    def add_tree(self, root: Cluster, layout: bool=True) -> Cluster:
        """Place and emit a nested cluster tree."""
        self.root = root
        if layout: GridLayout(root)
        self.add_cluster(root)
        return self.root

    def render_plain(self, **kwargs) -> str:
        """Generate DOT text description of graph."""
        return Digraph.subpipe(self, format='plain', **kwargs)

    def render_json(self, **kwargs) -> str:
        """Generate JSON description of graph."""
        return Digraph.subpipe(self, format='json', **kwargs)

    def render_svg(self, output: str=None, overlay: bool=True, **kwargs) -> str:
        """Render graph to SVG and add optional layers."""
        svg = Digraph.subpipe(self, format='svg')

        def gather(cluster: Cluster):
            clusters = [cluster]
            for node in cluster.nodes:
                if not node.cluster: continue
                clusters.extend(gather(node))
            return clusters

        if overlay: 
            svg = svg_add_layers(svg, gather(self.root), insert='graph0', **kwargs)
            
        return save_graph(output, svg, 'SVG')

    @staticmethod
    def subpipe(graph: Digraph, format: str='plain', engine: str='neato', 
                invert: bool=False, output: str|Path=None) -> str:
        """Run Graphviz in a subprocess and return the output"""
        args = [engine, f"-T{format}"]

        if invert: # flip y-axis
            args.append('-y')

        if engine == 'neato': # pin layout
            args.append('-n2') 

        proc = subprocess.run(args, 
            input=(graph or self).source.encode('utf-8'),
            stdout=subprocess.PIPE, check=True)

        return save_graph(output, proc.stdout.decode('utf-8'))

    @staticmethod
    def parse_graph_size(plain: str) -> tuple[float, float]:
        """Parse graph dimensions from dot output"""
        for line in plain.splitlines():
            parts = line.split()
            if parts and parts[0] == 'graph':
                # graph <scale> <width> <height>
                return float(parts[2]), float(parts[3])
        raise ValueError("plain graph line not found")

    @staticmethod
    def parse_plain_nodes(plain: str) -> dict[str, BBox]:
        """Parse node bounding boxes from dot output"""
        nodes: dict[str, BBox] = {}
        for line in plain.splitlines():
            parts = line.split()
            if not parts or parts[0] != 'node': continue
            try:
                x = float(parts[2])
                y = float(parts[3])
                w = float(parts[4])
                h = float(parts[5])
            except ValueError as error:
                raise ValueError(f"Could not parse dot output for node: {parts} ({error})")

            #bbox = BBox(x - w / 2, y - h / 2, x + w / 2, y + h / 2)
            nodes[parts[1]] = bbox = BBox.make(x, y, w, h)

        return nodes


#############################
## Example graph definition
#############################
def test_graph(name: str='test'):
    """Generates an example graph definition"""
    return Cluster(
        name=name,
        label='',
        fill='#eeeeee',
        nodes=[
            Cluster(name='GROUP_A', label='Group A', fill='#FF00FF', nodes=[
                Node('NODE_A1', 'Node A1 Extended', align='center'),
                Cluster('SUBGROUP_B', 'Subgroup B', fill='#00FF00', below=True, nodes=[
                    Node('NODE_B1', 'Node B1'),
                    Node('NODE_B2', 'Node B2', after=True)],
                    edges=[Edge('NODE_B1', 'NODE_B2')]
                ),
                Node('NODE_A2', 'Node A2', below=True),
                Node('NODE_A3', 'Node A3', after=True)],
                edges=[Edge('NODE_A2', 'NODE_A3')]
            ),
            Cluster(
                name='GROUP_C',
                label='Group C',
                fill='#3d6cd9',
                align='center-parent',
                below=True,
                nodes=[
                    Node('NODE_C1', 'Node C1', fill='#85a9fd', bold=True),
                    Node('NODE_C2', 'Node C2', fill='#85a9fd', shape='box3d', after=True),
                ],
                edges=[Edge('NODE_C1', 'NODE_C2')],
            ),
            Cluster(
                name='GROUP_D',
                label='Group D',
                fill='#d98e3d',
                after='GROUP_A',
                nodes=[
                    Node('NODE_D1', 'Node D1'),
                    Node('NODE_D2', 'Node D2 Overflow', after=True),
                ],
                edges=[Edge('NODE_D1', 'NODE_D2')],
            ),
            Cluster(
                name='GROUP_E',
                label='Group E',
                fill='#d9cf3d',
                align='center-below',
                nodes=[
                    Node('NODE_E1', 'Node E1'),
                    Node('NODE_E2', 'Node E2', after=True),
                    Node('NODE_E3', 'Node E3', below='NODE_E1'),
                    Node('NODE_E4', 'Node E4', after=True),
                ],
                edges=[
                    Edge('NODE_E1', 'NODE_E3'),
                    Edge('NODE_E2', 'NODE_E4'),
                ],
            ),
        ],
    )


#######################
## DOT file utilities
#######################
def load_graph(path: Path) -> pydot.Dot:
    """Load Graphviz DOT definition from path."""
    graphs = pydot.graph_from_dot_file(str(path))
    if not graphs:
        raise RuntimeError(f"Could not parse DOT file: {path}")
    return graphs[0]

def save_graph(path: str|Path, contents: str, type: str=None) -> str:
    """Common SVG/DOT file writing utility"""
    if not path: return contents
    path = Path(path)
    if not type: type = path.suffix.strip('.').upper()
    path.write_text(contents, encoding='utf-8')
    log.info(f"Saved {type} to: {path}")
    return contents

def render_svg(graph: pydot.Dot, out: Path) -> str:
    """Render graph to SVG and save output."""
    svg = graph.create_svg().decode('utf-8')
    return save_graph(out, svg, 'SVG')
    
def render_html(graph: pydot.Dot, out: Path, title: str = 'diagram') -> str:
    """Render graph to HTML with embedded SVG."""
    svg = graph.create_svg().decode('utf-8')
    html = f"""<!doctype html>
<html>
<head><meta charset="utf-8"><title>{title}</title></head>
<body>{svg}</body>
</html>
"""
    return save_graph(out, html, 'HTML')

def render_graph(input: Path, output: Path, 
                 format: Literal['svg', 'html'] = 'svg',
                 engine: Literal['dot', 'neato'] = 'dot'):
    """Load Graphviz DOT definition and render to SVG or HTML."""
    log.info(f"Rendering Graphviz DOT diagram:\n\n   * input:  {input}\n   * output: {output}\n   * format: {format}\n   * layout: {layout}\n")

    graph = load_graph(input)
    graph.set_prog(layout)

    if format == 'svg':
        render_svg(graph, output)
    elif args.format == 'html':
        render_html(graph, output, title=output.stem)
    else:
        raise ValueError(f"Graph export format must be svg or html (was: {format})")


###################
## CLI entrypoint
###################
if not sys.warnoptions: # override with -W (https://stackoverflow.com/a/49305952)
    warnings.filterwarnings('ignore', category=RuntimeWarning, module='runpy')

if __name__ == "__main__":
    log = logging.config()
    CLI(render_dot, as_positional=False)
else:
    log = logging.getLogger(__name__)

