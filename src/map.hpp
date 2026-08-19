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
   /**
  * the internal type of data.
  * it should have a default constructor, a copy constructor.
  * You can use sjtu::map as value_type by typedef.
    */
   typedef pair<const Key, T> value_type;

  private:
   struct Node {
      value_type data;
      Node *left;
      Node *right;
      Node *parent;
      int height;
      Node(const value_type &v)
         : data(v), left(nullptr), right(nullptr), parent(nullptr), height(1) {}
   };

   Node *root;
   size_t _size;
   Compare cmp;

   static int height(Node *n) { return n ? n->height : 0; }

   static int max2(int a, int b) { return a > b ? a : b; }

   static void update(Node *n) {
      n->height = 1 + max2(height(n->left), height(n->right));
   }

   static int balance(Node *n) {
      return height(n->left) - height(n->right);
   }

   bool equalKey(const Key &a, const Key &b) const {
      return !cmp(a, b) && !cmp(b, a);
   }

   void setChild(Node *parent, Node *oldChild, Node *newChild) {
      if (parent == nullptr) {
         root = newChild;
      } else if (parent->left == oldChild) {
         parent->left = newChild;
      } else {
         parent->right = newChild;
      }
      if (newChild) newChild->parent = parent;
   }

   Node *rotateRight(Node *y) {
      Node *x = y->left;
      Node *t = x->right;
      x->right = y;
      y->left = t;
      if (t) t->parent = y;
      x->parent = y->parent;
      y->parent = x;
      update(y);
      update(x);
      return x;
   }

   Node *rotateLeft(Node *x) {
      Node *y = x->right;
      Node *t = y->left;
      y->left = x;
      x->right = t;
      if (t) t->parent = x;
      y->parent = x->parent;
      x->parent = y;
      update(x);
      update(y);
      return y;
   }

   Node *rebalanceNode(Node *n) {
      update(n);
      int bf = balance(n);
      if (bf > 1) {
         if (balance(n->left) >= 0) {
            return rotateRight(n);
         } else {
            n->left = rotateLeft(n->left);
            return rotateRight(n);
         }
      } else if (bf < -1) {
         if (balance(n->right) <= 0) {
            return rotateLeft(n);
         } else {
            n->right = rotateRight(n->right);
            return rotateLeft(n);
         }
      }
      return n;
   }

   // rebalance from a node upward to the root (used by both insert and erase)
   void rebalanceFrom(Node *node) {
      while (node) {
         Node *gp = node->parent;
         Node *nr = rebalanceNode(node);
         setChild(gp, node, nr);
         node = gp;
      }
   }

   void transplant(Node *u, Node *v) {
      if (u->parent == nullptr) {
         root = v;
      } else if (u == u->parent->left) {
         u->parent->left = v;
      } else {
         u->parent->right = v;
      }
      if (v) v->parent = u->parent;
   }

   static Node *minimum(Node *n) {
      while (n && n->left) n = n->left;
      return n;
   }

   Node *findNode(const Key &key) const {
      Node *cur = root;
      while (cur) {
         if (equalKey(key, cur->data.first)) return cur;
         else if (cmp(key, cur->data.first)) cur = cur->left;
         else cur = cur->right;
      }
      return nullptr;
   }

   Node *copyTree(Node *src) {
      if (!src) return nullptr;
      Node *n = new Node(src->data);
      n->left = copyTree(src->left);
      if (n->left) n->left->parent = n;
      n->right = copyTree(src->right);
      if (n->right) n->right->parent = n;
      n->height = src->height;
      return n;
   }

   void clearNode(Node *n) {
      if (!n) return;
      clearNode(n->left);
      clearNode(n->right);
      delete n;
   }

  public:
   /**
  * the internal type of data.
  * it should have a default constructor, a copy constructor.
  * You can use sjtu::map as value_type by typedef.
    */

   /**
  * see BidirectionalIterator at CppReference for help.
  *
  * if there is anything wrong throw invalid_iterator.
  *     like it = map.begin(); --it;
  *       or it = map.end(); ++end();
    */
   class const_iterator;
   class iterator {
      public:
       /**
    * node pointer and owning container; public so that cross-type
    * comparisons and iterator factories can access them.
        */
       Node *it;
       map *m;

       iterator() : it(nullptr), m(nullptr) {}

       iterator(const iterator &other) : it(other.it), m(other.m) {}

       iterator(Node *p, map *mp) : it(p), m(mp) {}

       /**
    * iter++
        */
       iterator operator++(int) {
          iterator tmp = *this;
          ++(*this);
          return tmp;
       }

       /**
    * ++iter
        */
       iterator &operator++() {
          if (it == nullptr) throw invalid_iterator();
          if (it->right != nullptr) {
             it = it->right;
             while (it->left != nullptr) it = it->left;
          } else {
             Node *x = it;
             Node *p = x->parent;
             while (p != nullptr && x == p->right) {
                x = p;
                p = p->parent;
             }
             it = p;
          }
          return *this;
       }

       /**
    * iter--
        */
       iterator operator--(int) {
          iterator tmp = *this;
          --(*this);
          return tmp;
       }

       /**
    * --iter
        */
       iterator &operator--() {
          if (it == nullptr) {
             // --end() : go to the last element
             if (m == nullptr) throw invalid_iterator();
             Node *x = m->root;
             if (x == nullptr) throw invalid_iterator();
             while (x->right != nullptr) x = x->right;
             it = x;
             return *this;
          }
          if (it->left != nullptr) {
             it = it->left;
             while (it->right != nullptr) it = it->right;
          } else {
             Node *x = it;
             Node *p = x->parent;
             while (p != nullptr && x == p->left) {
                x = p;
                p = p->parent;
             }
             if (p == nullptr) throw invalid_iterator();
             it = p;
          }
          return *this;
       }

       /**
    * a operator to check whether two iterators are same (pointing to the same memory).
        */
       value_type &operator*() const {
          if (it == nullptr) throw invalid_iterator();
          return it->data;
       }

       bool operator==(const iterator &rhs) const { return it == rhs.it && m == rhs.m; }

       bool operator==(const const_iterator &rhs) const { return it == rhs.it && m == rhs.m; }

       /**
    * some other operator for iterator.
        */
       bool operator!=(const iterator &rhs) const { return it != rhs.it || m != rhs.m; }

       bool operator!=(const const_iterator &rhs) const { return it != rhs.it || m != rhs.m; }

       /**
    * for the support of it->first.
        */
       value_type *operator->() const noexcept {
          if (it == nullptr) return nullptr;
          return &(it->data);
       }
   };
   class const_iterator {
      public:
       Node *it;
       const map *m;

       const_iterator() : it(nullptr), m(nullptr) {}

       const_iterator(const const_iterator &other) : it(other.it), m(other.m) {}

       const_iterator(const iterator &other) : it(other.it), m(other.m) {}

       const_iterator(Node *p, const map *mp) : it(p), m(mp) {}

       const_iterator operator++(int) {
          const_iterator tmp = *this;
          ++(*this);
          return tmp;
       }

       const_iterator &operator++() {
          if (it == nullptr) throw invalid_iterator();
          if (it->right != nullptr) {
             it = it->right;
             while (it->left != nullptr) it = it->left;
          } else {
             Node *x = it;
             Node *p = x->parent;
             while (p != nullptr && x == p->right) {
                x = p;
                p = p->parent;
             }
             it = p;
          }
          return *this;
       }

       const_iterator operator--(int) {
          const_iterator tmp = *this;
          --(*this);
          return tmp;
       }

       const_iterator &operator--() {
          if (it == nullptr) {
             if (m == nullptr) throw invalid_iterator();
             Node *x = m->root;
             if (x == nullptr) throw invalid_iterator();
             while (x->right != nullptr) x = x->right;
             it = x;
             return *this;
          }
          if (it->left != nullptr) {
             it = it->left;
             while (it->right != nullptr) it = it->right;
          } else {
             Node *x = it;
             Node *p = x->parent;
             while (p != nullptr && x == p->left) {
                x = p;
                p = p->parent;
             }
             if (p == nullptr) throw invalid_iterator();
             it = p;
          }
          return *this;
       }

       const value_type &operator*() const {
          if (it == nullptr) throw invalid_iterator();
          return it->data;
       }

       bool operator==(const const_iterator &rhs) const { return it == rhs.it && m == rhs.m; }

       bool operator==(const iterator &rhs) const { return it == rhs.it && m == rhs.m; }

       bool operator!=(const const_iterator &rhs) const { return it != rhs.it || m != rhs.m; }

       bool operator!=(const iterator &rhs) const { return it != rhs.it || m != rhs.m; }

       const value_type *operator->() const noexcept {
          if (it == nullptr) return nullptr;
          return &(it->data);
       }
   };

   /**
  * two constructors
    */
   map() : root(nullptr), _size(0), cmp() {}

   map(const map &other) : root(nullptr), _size(0), cmp(other.cmp) {
      root = copyTree(other.root);
      _size = other._size;
   }

   /**
  * assignment operator
    */
   map &operator=(const map &other) {
      if (this == &other) return *this;
      clearNode(root);
      root = nullptr;
      cmp = other.cmp;
      root = copyTree(other.root);
      _size = other._size;
      return *this;
   }

   /**
  * Destructors
    */
   ~map() {
      clearNode(root);
   }

   /**
  * access specified element with bounds checking
    */
   T &at(const Key &key) {
      Node *n = findNode(key);
      if (n == nullptr) throw index_out_of_bound();
      return n->data.second;
   }

   const T &at(const Key &key) const {
      Node *n = findNode(key);
      if (n == nullptr) throw index_out_of_bound();
      return n->data.second;
   }

   /**
  * access specified element
    */
   T &operator[](const Key &key) {
      Node *n = findNode(key);
      if (n) return n->data.second;
      value_type v(key, T());
      pair<iterator, bool> res = insert(v);
      return res.first.it->data.second;
   }

   /**
  * behave like at() throw index_out_of_bound if such key does not exist.
    */
   const T &operator[](const Key &key) const {
      Node *n = findNode(key);
      if (n == nullptr) throw index_out_of_bound();
      return n->data.second;
   }

   /**
  * return a iterator to the beginning
    */
   iterator begin() { return iterator(minimum(root), this); }

   const_iterator cbegin() const { return const_iterator(minimum(root), this); }

   /**
  * return a iterator to the end (past-the-end)
    */
   iterator end() { return iterator(nullptr, this); }

   const_iterator cend() const { return const_iterator(nullptr, this); }

   /**
  * checks whether the container is empty
    */
   bool empty() const { return _size == 0; }

   /**
  * returns the number of elements.
    */
   size_t size() const { return _size; }

   /**
  * clears the contents
    */
   void clear() {
      clearNode(root);
      root = nullptr;
      _size = 0;
   }

   /**
  * insert an element.
    */
   pair<iterator, bool> insert(const value_type &value) {
      Node *parent = nullptr;
      Node *cur = root;
      while (cur != nullptr) {
         parent = cur;
         if (equalKey(value.first, cur->data.first)) {
            return pair<iterator, bool>(iterator(cur, this), false);
         } else if (cmp(value.first, cur->data.first)) {
            cur = cur->left;
         } else {
            cur = cur->right;
         }
      }
      Node *node = new Node(value);
      node->parent = parent;
      if (parent == nullptr) {
         root = node;
      } else if (cmp(value.first, parent->data.first)) {
         parent->left = node;
      } else {
         parent->right = node;
      }
      _size++;
      rebalanceFrom(node);
      return pair<iterator, bool>(iterator(node, this), true);
   }

   /**
  * erase the element at pos.
    */
   void erase(iterator pos) {
      if (pos.it == nullptr) throw invalid_iterator();
      if (pos.m != this) throw invalid_iterator();
      Node *z = pos.it;
      Node *y = z;
      Node *x = nullptr;
      Node *xParent = nullptr;
      if (z->left == nullptr) {
         x = z->right;
         xParent = z->parent;
         transplant(z, x);
      } else if (z->right == nullptr) {
         x = z->left;
         xParent = z->parent;
         transplant(z, x);
      } else {
         y = minimum(z->right);
         if (y->parent == z) {
            xParent = y;
            x = y->right;
         } else {
            xParent = y->parent;
            x = y->right;
            transplant(y, y->right);
            y->right = z->right;
            y->right->parent = y;
         }
         transplant(z, y);
         y->left = z->left;
         y->left->parent = y;
      }
      delete z;
      _size--;
      rebalanceFrom(xParent);
   }

   /**
  * Returns the number of elements with key equivalent to the specified argument.
    */
   size_t count(const Key &key) const {
      return findNode(key) != nullptr ? 1 : 0;
   }

   /**
  * Finds an element with key equivalent to key.
    */
   iterator find(const Key &key) {
      return iterator(findNode(key), this);
   }

   const_iterator find(const Key &key) const {
      return const_iterator(findNode(key), this);
   }
};

}

#endif
