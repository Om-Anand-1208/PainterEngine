"""Prototype adapter to the checked-out engine generator. No source writes.
Use make_tree(kit, veg, cards, seed) with modules loaded by generate_m7b_refined.py.
Tube-per-edge is a diagnostic, not a final smooth branch mesh.
"""
from crown_growth import generate, validate

def make_tree(kit, veg, cards, seed=817):
    graph=generate(seed);validate(graph)
    trunk=kit.Geometry();leaves=[kit.Geometry() for _ in range(4)]
    p=graph['positions'];r=graph['radius'];parent=graph['parent']
    for i in range(1,len(p)):
        j=parent[i];veg.tube(trunk,tuple(p[j]),tuple(p[i]),r[j],r[i])
    for c in graph['cards']:
        cards.append_card(leaves[c['sprite']],tuple(c['anchor']),tuple(c['direction']),c['width'],c['height'],c['roll'])
    return {'trunk':trunk,**{f'leaf{i}':g for i,g in enumerate(leaves)}}
