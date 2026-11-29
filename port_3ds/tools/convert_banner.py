#!/usr/bin/env python3
"""cia/banner.gltf -> cia/banner.cgfx con pycgfx y los parches que glTF no
puede expresar.

Basado en tools/banner/convert_banner_cgfx.py de ClouDS Music FA
(https://github.com/Epic0522/ClouDS-Music-FA), cuyo banner esta probado en la
consola:
  - El nodo 'name' (el logo) en billboard YAxial (5): mira siempre a la
    camara mientras el menu HOME gira 'world'.
  - mesh_node_name en cada malla (pycgfx lo deja vacio; los banners oficiales
    lo rellenan).
  - Sin skinning ni flujos de indices/pesos de hueso (cuelgan el menu HOME).
  - Materiales mate: sin la etapa especular, que con la luz del menu HOME
    deja el modelo y el logo casi blancos.
  - Menos de 512 KiB.

    python tools/convert_banner.py [cia/banner.gltf] [cia/banner.cgfx]
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
PORT = os.path.dirname(HERE)
sys.path.insert(0, os.path.join(HERE, 'pycgfx'))

import gltflib  # noqa: E402
import main as pycgfx  # noqa: E402
from cgfx.mtob import ColorFloat, FragmentLightingFlags  # noqa: E402
from cgfx.primitives import VertexAttributeUsage  # noqa: E402
from cgfx.sobj import BillboardMode  # noqa: E402

MESH_NODES = ('name', 'Baldi')      # nodos con malla
LIMIT = 0x80000


def main():
    src = sys.argv[1] if len(sys.argv) > 1 else os.path.join(PORT, 'cia', 'banner.gltf')
    dst = sys.argv[2] if len(sys.argv) > 2 else os.path.join(PORT, 'cia', 'banner.cgfx')
    gltf = gltflib.GLTF.load(src, load_file_resources=True)
    cgfx = pycgfx.convert_gltf(gltf)

    assert list(cgfx.data.models) == ['COMMON'], list(cgfx.data.models)
    model = cgfx.data.models['COMMON']
    bones = model.skeleton.bones
    for needed in ('COMMON', 'world', 'Baldi', 'name'):
        assert bones[needed] is not None, 'falta el nodo ' + needed
    bones['name'].billboard_mode = BillboardMode.YAxial

    nodes = []
    for mesh in model.meshes.data.contents:
        node = next((n for n in MESH_NODES if mesh.name == n or mesh.name.startswith(n + '_')), None)
        assert node, 'malla sin nodo: ' + mesh.name
        mesh.mesh_node_name = node
        nodes.append(node)

    for shape in model.shapes.data.contents:
        for ps in shape.primitive_sets.data.contents:
            assert ps.skinning_mode == 0, '%s usa skinning %d' % (shape.name, ps.skinning_mode)
        for attr in shape.vertex_attributes.data.contents:
            streams = attr.vertex_streams.data.contents if hasattr(attr, 'vertex_streams') else (attr,)
            for st in streams:
                assert st.usage not in (VertexAttributeUsage.BoneIndex, VertexAttributeUsage.BoneWeight), \
                    shape.name + ' lleva indices/pesos de hueso'

    mats = []
    for name in model.materials:
        m = model.materials[name]
        m.material_color.constant[0] = ColorFloat(0, 0, 0, 1)
        spec = m.fragment_shader.texture_combiners[2]
        spec.src_rgb = 0xFFF
        spec.combine_rgb = 0
        m.fragment_shader.fragment_lighting.flags = FragmentLightingFlags(0)
        m.fragment_shader.fragment_lighting_table.distribution_0_sampler = None
        mats.append(name)

    data = pycgfx.write(cgfx)
    assert len(data) < LIMIT, 'CGFX de %d bytes (max %d)' % (len(data), LIMIT)
    with open(dst, 'wb') as f:
        f.write(data)
    print('%s: %d bytes; name en billboard YAxial (5); mallas: %s; materiales mate: %s; '
          'sin animacion (el menu HOME gira world)' %
          (os.path.relpath(dst, PORT), len(data), ', '.join(nodes), ', '.join(mats)))


if __name__ == '__main__':
    main()
