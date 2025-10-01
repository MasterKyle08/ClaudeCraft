#pragma once

#include "../Math/MathTypes.h"
#include "../Rendering/Frustum.h"
#include <vector>
#include <memory>

namespace World {
    template<typename T>
    class Octree {
    private:
        struct Node {
            Rendering::AABB bounds;
            std::vector<T*> objects;
            std::unique_ptr<Node> children[8];
            bool isLeaf;
            int depth;

            Node(const Rendering::AABB& bounds, int depth)
                : bounds(bounds), isLeaf(true), depth(depth) {}
        };

        std::unique_ptr<Node> m_root;
        int m_maxDepth;
        int m_maxObjects;

        void Subdivide(Node* node) {
            if (!node->isLeaf) return;

            node->isLeaf = false;
            Math::Vec3 center = node->bounds.GetCenter();
            Math::Vec3 extent = node->bounds.GetExtents();
            Math::Vec3 halfExtent = extent * 0.5f;

            for (int i = 0; i < 8; i++) {
                Math::Vec3 offset(
                    (i & 1) ? halfExtent.x : -halfExtent.x,
                    (i & 2) ? halfExtent.y : -halfExtent.y,
                    (i & 4) ? halfExtent.z : -halfExtent.z
                );

                Math::Vec3 childCenter = center + offset;
                Rendering::AABB childBounds(
                    childCenter - halfExtent,
                    childCenter + halfExtent
                );

                node->children[i] = std::make_unique<Node>(childBounds, node->depth + 1);
            }

            for (T* obj : node->objects) {
                for (int i = 0; i < 8; i++) {
                    if (Contains(node->children[i]->bounds, obj)) {
                        node->children[i]->objects.push_back(obj);
                    }
                }
            }

            node->objects.clear();
        }

        bool Contains(const Rendering::AABB& bounds, T* obj) {
            return true;
        }

        void Insert(Node* node, T* obj, const Rendering::AABB& objBounds) {
            if (!node->isLeaf) {
                for (int i = 0; i < 8; i++) {
                    if (Intersects(node->children[i]->bounds, objBounds)) {
                        Insert(node->children[i].get(), obj, objBounds);
                    }
                }
                return;
            }

            node->objects.push_back(obj);

            if (node->objects.size() > static_cast<size_t>(m_maxObjects) &&
                node->depth < m_maxDepth) {
                Subdivide(node);
            }
        }

        bool Intersects(const Rendering::AABB& a, const Rendering::AABB& b) {
            return (a.min.x <= b.max.x && a.max.x >= b.min.x) &&
                (a.min.y <= b.max.y && a.max.y >= b.min.y) &&
                (a.min.z <= b.max.z && a.max.z >= b.min.z);
        }

        void Query(Node* node, const Rendering::Frustum& frustum, std::vector<T*>& result) {
            if (!frustum.IsAABBVisible(node->bounds)) {
                return;
            }

            if (node->isLeaf) {
                result.insert(result.end(), node->objects.begin(), node->objects.end());
            }
            else {
                for (int i = 0; i < 8; i++) {
                    if (node->children[i]) {
                        Query(node->children[i].get(), frustum, result);
                    }
                }
            }
        }

    public:
        Octree(const Rendering::AABB& bounds, int maxDepth = 8, int maxObjects = 8)
            : m_maxDepth(maxDepth), m_maxObjects(maxObjects) {
            m_root = std::make_unique<Node>(bounds, 0);
        }

        void Insert(T* obj, const Rendering::AABB& bounds) {
            Insert(m_root.get(), obj, bounds);
        }

        void Query(const Rendering::Frustum& frustum, std::vector<T*>& result) {
            Query(m_root.get(), frustum, result);
        }

        void Clear() {
            m_root = std::make_unique<Node>(m_root->bounds, 0);
        }
    };
}