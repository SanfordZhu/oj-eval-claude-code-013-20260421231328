/**
* implement a container like std::map
*/
#ifndef SJTU_MAP_HPP
#define SJTU_MAP_HPP

// only for std::less<T>
#include <functional>
#include <cstddef>
#include "utility.hpp"
#include "exceptions.hpp"

namespace sjtu {

template<
   class Key,
   class T,
   class Compare = std::less <Key>
   > class map {
  public:
   typedef pair<const Key, T> value_type;

  private:
   struct Node {
      value_type data;
      Node *left;
      Node *right;
      Node *parent;
      int height;

      Node(const value_type &v, Node *p = nullptr)
         : data(v), left(nullptr), right(nullptr), parent(p), height(1) {}
   };

   Node *root;
   size_t sz;
   Compare cmp;

   // returns true if a < b
   bool less(const Key &a, const Key &b) const { return cmp(a, b); }
   bool equal(const Key &a, const Key &b) const {
      return !cmp(a, b) && !cmp(b, a);
   }

   static int height(Node *n) { return n ? n->height : 0; }
   static void updateHeight(Node *n) {
      int lh = height(n->left);
      int rh = height(n->right);
      n->height = (lh > rh ? lh : rh) + 1;
   }
   static int getBalance(Node *n) {
      return height(n->left) - height(n->right);
   }

   // rotate right: y is top, x becomes new top
   Node *rotateRight(Node *y) {
      Node *x = y->left;
      Node *T2 = x->right;

      x->right = y;
      y->left = T2;

      // fix parents
      x->parent = y->parent;
      y->parent = x;
      if (T2) T2->parent = y;

      updateHeight(y);
      updateHeight(x);
      return x;
   }

   Node *rotateLeft(Node *x) {
      Node *y = x->right;
      Node *T2 = y->left;

      y->left = x;
      x->right = T2;

      y->parent = x->parent;
      x->parent = y;
      if (T2) T2->parent = x;

      updateHeight(x);
      updateHeight(y);
      return y;
   }

   Node *rebalance(Node *n) {
      updateHeight(n);
      int bf = getBalance(n);
      if (bf > 1) {
         if (getBalance(n->left) < 0) {
            n->left = rotateLeft(n->left);
            n->left->parent = n;
         }
         return rotateRight(n);
      }
      if (bf < -1) {
         if (getBalance(n->right) > 0) {
            n->right = rotateRight(n->right);
            n->right->parent = n;
         }
         return rotateLeft(n);
      }
      return n;
   }

   // insert recursive, returns new subtree root and sets inserted node
   Node *insertNode(Node *n, Node *parent, const value_type &v,
                    Node *&inserted, bool &ok) {
      if (!n) {
         Node *nn = new Node(v, parent);
         inserted = nn;
         ok = true;
         return nn;
      }
      if (less(v.first, n->data.first)) {
         n->left = insertNode(n->left, n, v, inserted, ok);
      } else if (less(n->data.first, v.first)) {
         n->right = insertNode(n->right, n, v, inserted, ok);
      } else {
         inserted = n;
         ok = false;
         return n;
      }
      return rebalance(n);
   }

   Node *findMin(Node *n) const {
      while (n && n->left) n = n->left;
      return n;
   }
   Node *findMax(Node *n) const {
      while (n && n->right) n = n->right;
      return n;
   }

   // Erase the node pointed to by target from subtree rooted at n.
   // Returns new subtree root.
   Node *eraseNode(Node *n, Node *target) {
      if (!n) return nullptr;
      if (n == target) {
         // found
         if (!n->left || !n->right) {
            Node *child = n->left ? n->left : n->right;
            if (child) child->parent = n->parent;
            delete n;
            return child;
         }
         // Two children: structurally swap with in-order successor
         Node *succ = findMin(n->right);
         // Detach succ from its position, then put it where n is.
         // Remove succ from right subtree first (succ has no left child).
         // But succ may be n->right itself.
         if (succ == n->right) {
            // n->right becomes succ; succ takes n's left, keep succ->right
            Node *L = n->left;
            Node *SR = succ->right;
            succ->left = L;
            succ->right = SR; // unchanged
            succ->parent = n->parent;
            if (L) L->parent = succ;
            // SR parent is already succ
            delete n;
            return rebalance(succ);
         } else {
            // succ is deeper in right subtree, succ->left is null
            // Remove succ from its parent: succ's parent points to succ->right
            Node *sp = succ->parent;
            Node *sr = succ->right;
            sp->left = sr; // succ was left child of sp (since it's minimum in subtree starting at n->right)
            if (sr) sr->parent = sp;
            // Now put succ where n is
            succ->left = n->left;
            succ->right = n->right;
            succ->parent = n->parent;
            if (succ->left) succ->left->parent = succ;
            if (succ->right) succ->right->parent = succ;
            delete n;
            // Now we need to rebalance upward from sp up to succ.
            // Rebalance along the path: walk up from sp until we reach succ, rebalancing each.
            // Use recursion helper: rebalance path from sp to succ.
            return rebalancePath(succ, sp);
         }
      }
      if (less(target->data.first, n->data.first)) {
         n->left = eraseNode(n->left, target);
         if (n->left) n->left->parent = n;
      } else {
         n->right = eraseNode(n->right, target);
         if (n->right) n->right->parent = n;
      }
      return rebalance(n);
   }

   // Rebalance all ancestors of 'bottom' up to and including 'top'.
   // top is the root of this subtree. bottom is a descendant. Returns new top.
   Node *rebalancePath(Node *top, Node *bottom) {
      // Collect ancestors from bottom to top
      // Simpler: do it iteratively using parent pointers
      Node *cur = bottom;
      while (cur != top) {
         Node *p = cur->parent;
         bool isLeft = (p->left == cur);
         Node *newCur = rebalance(cur);
         if (isLeft) p->left = newCur;
         else p->right = newCur;
         newCur->parent = p;
         cur = p;
      }
      // Finally rebalance top
      return rebalance(top);
   }

   Node *findNode(Node *n, const Key &key) const {
      while (n) {
         if (less(key, n->data.first)) n = n->left;
         else if (less(n->data.first, key)) n = n->right;
         else return n;
      }
      return nullptr;
   }

   Node *cloneTree(Node *n, Node *parent) {
      if (!n) return nullptr;
      Node *nn = new Node(n->data, parent);
      nn->height = n->height;
      nn->left = cloneTree(n->left, nn);
      nn->right = cloneTree(n->right, nn);
      return nn;
   }

   void destroyTree(Node *n) {
      if (!n) return;
      destroyTree(n->left);
      destroyTree(n->right);
      delete n;
   }

   // Next in-order node
   static Node *nextNode(Node *n) {
      if (!n) return nullptr;
      if (n->right) {
         n = n->right;
         while (n->left) n = n->left;
         return n;
      }
      while (n->parent && n->parent->right == n) n = n->parent;
      return n->parent;
   }

   // Prev in-order node
   static Node *prevNode(Node *n) {
      if (!n) return nullptr;
      if (n->left) {
         n = n->left;
         while (n->right) n = n->right;
         return n;
      }
      while (n->parent && n->parent->left == n) n = n->parent;
      return n->parent;
   }

  public:
   class const_iterator;
   class iterator {
      friend class map;
      friend class const_iterator;
      private:
       const map *container;
       Node *node; // nullptr means end()
      public:
       iterator() : container(nullptr), node(nullptr) {}
       iterator(const map *c, Node *n) : container(c), node(n) {}
       iterator(const iterator &other) : container(other.container), node(other.node) {}

       iterator operator++(int) {
          if (node == nullptr) throw invalid_iterator();
          iterator tmp = *this;
          node = nextNode(node);
          return tmp;
       }

       iterator &operator++() {
          if (node == nullptr) throw invalid_iterator();
          node = nextNode(node);
          return *this;
       }

       iterator operator--(int) {
          if (container == nullptr) throw invalid_iterator();
          if (node == nullptr) {
             // end(): move to last
             if (container->root == nullptr) throw invalid_iterator();
             iterator tmp = *this;
             node = container->findMax(container->root);
             return tmp;
          }
          Node *p = prevNode(node);
          if (p == nullptr) throw invalid_iterator();
          iterator tmp = *this;
          node = p;
          return tmp;
       }

       iterator &operator--() {
          if (container == nullptr) throw invalid_iterator();
          if (node == nullptr) {
             if (container->root == nullptr) throw invalid_iterator();
             node = container->findMax(container->root);
             return *this;
          }
          Node *p = prevNode(node);
          if (p == nullptr) throw invalid_iterator();
          node = p;
          return *this;
       }

       value_type &operator*() const {
          if (!node) throw invalid_iterator();
          return node->data;
       }

       bool operator==(const iterator &rhs) const {
          return container == rhs.container && node == rhs.node;
       }
       bool operator==(const const_iterator &rhs) const {
          return container == rhs.container && node == rhs.node;
       }
       bool operator!=(const iterator &rhs) const { return !(*this == rhs); }
       bool operator!=(const const_iterator &rhs) const { return !(*this == rhs); }

       value_type *operator->() const noexcept {
          return &(node->data);
       }
   };

   class const_iterator {
      friend class map;
      friend class iterator;
      private:
       const map *container;
       Node *node;
      public:
       const_iterator() : container(nullptr), node(nullptr) {}
       const_iterator(const map *c, Node *n) : container(c), node(n) {}
       const_iterator(const const_iterator &other) : container(other.container), node(other.node) {}
       const_iterator(const iterator &other) : container(other.container), node(other.node) {}

       const_iterator operator++(int) {
          if (node == nullptr) throw invalid_iterator();
          const_iterator tmp = *this;
          node = nextNode(node);
          return tmp;
       }
       const_iterator &operator++() {
          if (node == nullptr) throw invalid_iterator();
          node = nextNode(node);
          return *this;
       }
       const_iterator operator--(int) {
          if (container == nullptr) throw invalid_iterator();
          if (node == nullptr) {
             if (container->root == nullptr) throw invalid_iterator();
             const_iterator tmp = *this;
             node = container->findMax(container->root);
             return tmp;
          }
          Node *p = prevNode(node);
          if (p == nullptr) throw invalid_iterator();
          const_iterator tmp = *this;
          node = p;
          return tmp;
       }
       const_iterator &operator--() {
          if (container == nullptr) throw invalid_iterator();
          if (node == nullptr) {
             if (container->root == nullptr) throw invalid_iterator();
             node = container->findMax(container->root);
             return *this;
          }
          Node *p = prevNode(node);
          if (p == nullptr) throw invalid_iterator();
          node = p;
          return *this;
       }
       const value_type &operator*() const {
          if (!node) throw invalid_iterator();
          return node->data;
       }
       bool operator==(const iterator &rhs) const {
          return container == rhs.container && node == rhs.node;
       }
       bool operator==(const const_iterator &rhs) const {
          return container == rhs.container && node == rhs.node;
       }
       bool operator!=(const iterator &rhs) const { return !(*this == rhs); }
       bool operator!=(const const_iterator &rhs) const { return !(*this == rhs); }
       const value_type *operator->() const noexcept {
          return &(node->data);
       }
   };

   map() : root(nullptr), sz(0) {}

   map(const map &other) : root(nullptr), sz(other.sz) {
      root = cloneTree(other.root, nullptr);
   }

   map &operator=(const map &other) {
      if (this == &other) return *this;
      destroyTree(root);
      root = cloneTree(other.root, nullptr);
      sz = other.sz;
      return *this;
   }

   ~map() {
      destroyTree(root);
      root = nullptr;
      sz = 0;
   }

   T &at(const Key &key) {
      Node *n = findNode(root, key);
      if (!n) throw index_out_of_bound();
      return n->data.second;
   }

   const T &at(const Key &key) const {
      Node *n = findNode(root, key);
      if (!n) throw index_out_of_bound();
      return n->data.second;
   }

   T &operator[](const Key &key) {
      Node *n = findNode(root, key);
      if (n) return n->data.second;
      // need to insert default; but T may not be default-constructible?
      // Standard map::operator[] requires T default-constructible.
      value_type v(key, T());
      Node *inserted = nullptr;
      bool ok = false;
      root = insertNode(root, nullptr, v, inserted, ok);
      if (root) root->parent = nullptr;
      if (ok) ++sz;
      return inserted->data.second;
   }

   const T &operator[](const Key &key) const {
      Node *n = findNode(root, key);
      if (!n) throw index_out_of_bound();
      return n->data.second;
   }

   iterator begin() {
      if (!root) return iterator(this, nullptr);
      return iterator(this, findMin(root));
   }
   const_iterator cbegin() const {
      if (!root) return const_iterator(this, nullptr);
      return const_iterator(this, findMin(root));
   }
   iterator end() { return iterator(this, nullptr); }
   const_iterator cend() const { return const_iterator(this, nullptr); }

   bool empty() const { return sz == 0; }
   size_t size() const { return sz; }

   void clear() {
      destroyTree(root);
      root = nullptr;
      sz = 0;
   }

   pair<iterator, bool> insert(const value_type &value) {
      Node *inserted = nullptr;
      bool ok = false;
      root = insertNode(root, nullptr, value, inserted, ok);
      if (root) root->parent = nullptr;
      if (ok) ++sz;
      return pair<iterator, bool>(iterator(this, inserted), ok);
   }

   void erase(iterator pos) {
      if (pos.container != this || pos.node == nullptr) throw invalid_iterator();
      root = eraseNode(root, pos.node);
      if (root) root->parent = nullptr;
      --sz;
   }

   size_t count(const Key &key) const {
      return findNode(root, key) ? 1 : 0;
   }

   iterator find(const Key &key) {
      Node *n = findNode(root, key);
      return iterator(this, n);
   }

   const_iterator find(const Key &key) const {
      Node *n = findNode(root, key);
      return const_iterator(this, n);
   }
};

}

#endif
