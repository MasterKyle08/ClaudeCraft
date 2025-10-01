#pragma once

#include <atomic>
#include <memory>

namespace Engine {
    template<typename T>
    class LockFreeQueue {
    private:
        struct Node {
            std::shared_ptr<T> data;
            std::atomic<Node*> next;

            Node() : next(nullptr) {}
        };

        std::atomic<Node*> m_head;
        std::atomic<Node*> m_tail;

    public:
        LockFreeQueue() {
            Node* dummy = new Node();
            m_head.store(dummy);
            m_tail.store(dummy);
        }

        ~LockFreeQueue() {
            while (Node* old_head = m_head.load()) {
                m_head.store(old_head->next);
                delete old_head;
            }
        }

        void Push(const T& value) {
            std::shared_ptr<T> new_data = std::make_shared<T>(value);
            Node* new_node = new Node();
            new_node->data = new_data;

            Node* old_tail = m_tail.load();
            while (true) {
                Node* tail_next = old_tail->next.load();
                if (tail_next == nullptr) {
                    if (old_tail->next.compare_exchange_weak(tail_next, new_node)) {
                        m_tail.compare_exchange_weak(old_tail, new_node);
                        return;
                    }
                }
                else {
                    m_tail.compare_exchange_weak(old_tail, tail_next);
                }
                old_tail = m_tail.load();
            }
        }

        bool Pop(T& result) {
            Node* old_head = m_head.load();
            while (true) {
                Node* tail = m_tail.load();
                Node* next = old_head->next.load();

                if (old_head == m_head.load()) {
                    if (old_head == tail) {
                        if (next == nullptr) {
                            return false;
                        }
                        m_tail.compare_exchange_weak(tail, next);
                    }
                    else {
                        if (next) {
                            result = *next->data;
                            if (m_head.compare_exchange_weak(old_head, next)) {
                                delete old_head;
                                return true;
                            }
                        }
                    }
                }
                old_head = m_head.load();
            }
        }

        bool IsEmpty() const {
            Node* head = m_head.load();
            Node* tail = m_tail.load();
            Node* next = head->next.load();
            return head == tail && next == nullptr;
        }
    };
}