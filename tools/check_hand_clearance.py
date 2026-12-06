"""Check glove intersections with the skinned face, hood, scarf and clothing."""
from mathutils.bvhtree import BVHTree


class HandClearance:
    def __init__(self, mesh):
        self.mesh = mesh
        self.hands = [[], []]
        self.obstacles = []
        groups = {group.index: group.name for group in mesh.vertex_groups}
        # The arm material includes sleeves and glove cuffs. Select triangles
        # whose vertices are driven primarily by the wrist/hand chains.
        hand_bones = [
            {f'node-Bone{i}' for i in range(44, 62)},
            {f'node-Bone{i}' for i in range(25, 43)},
        ]
        mesh.data.calc_loop_triangles()
        for triangle in mesh.data.loop_triangles:
            material = mesh.data.materials[triangle.material_index].name
            if material != 'p_jackf_01 1':
                self.obstacles.append(tuple(triangle.vertices))
                continue
            for hand, bones in zip(self.hands, hand_bones):
                if all(sum(g.weight for g in mesh.data.vertices[i].groups
                           if groups[g.group] in bones) > .5 for i in triangle.vertices):
                    hand.append(tuple(triangle.vertices))
        assert all(self.hands) and self.obstacles, 'Missing glove or body triangles'

    def intersections(self, depsgraph):
        mesh = self.mesh.evaluated_get(depsgraph)
        points = [mesh.matrix_world @ vertex.co for vertex in mesh.data.vertices]
        body = BVHTree.FromPolygons(points, self.obstacles, all_triangles=True)
        return [len(BVHTree.FromPolygons(points, hand, all_triangles=True).overlap(body))
                for hand in self.hands]
