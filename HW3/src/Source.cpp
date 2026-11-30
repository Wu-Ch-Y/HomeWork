// DS Homework 3: ChainNode / Chain / ChainIterator / Polynomial(circular list) / Available List
#include <iostream>
using namespace std;

template <class T> class Chain;
template <class T> class ChainIterator;
template <class T> class Polynomial;

// ---------------------------------------------------------------- ChainNode
template <class T>
class ChainNode {
    friend class Chain<T>;
    friend class ChainIterator<T>;
    friend class Polynomial<int>;      // 讓 Polynomial 能直接操作節點
    friend class Polynomial<double>;
public:
    ChainNode(const T& d = T(), ChainNode<T>* l = 0) : data(d), link(l) {}

    // ---- Available list (bonus)：把用過的節點回收，下次 GetNode 先拿回收的 ----
    static ChainNode<T>* GetNode(const T& d) {
        ChainNode<T>* x;
        if (av) { x = av; av = av->link; x->data = d; x->link = 0; }
        else      x = new ChainNode<T>(d);
        return x;
    }
    static void RetNode(ChainNode<T>*& x) {   // 回收單一節點，O(1)
        x->link = av; av = x; x = 0;
    }
    static void FreeAvailableList() {         // 程式結束前真正 delete
        while (av) { ChainNode<T>* t = av->link; delete av; av = t; }
    }
private:
    T data;
    ChainNode<T>* link;
    static ChainNode<T>* av;
};
template <class T> ChainNode<T>* ChainNode<T>::av = 0;

// ------------------------------------------------------------ ChainIterator
template <class T>
class ChainIterator {
public:
    ChainIterator(ChainNode<T>* startNode = 0) : current(startNode) {}
    T& operator*()  const { return current->data; }
    T* operator->() const { return &current->data; }
    ChainIterator& operator++() { current = current->link; return *this; } // 前置
    ChainIterator  operator++(int) { ChainIterator old = *this; current = current->link; return old; } // 後置
    bool operator!=(const ChainIterator& r) const { return current != r.current; }
    bool operator==(const ChainIterator& r) const { return current == r.current; }
private:
    ChainNode<T>* current;
};

// -------------------------------------------------------------------- Chain
template <class T>
class Chain {
public:
    typedef ChainIterator<T> iterator;
    Chain() : first(0), last(0) {}
    Chain(const Chain& o) : first(0), last(0) { for (ChainNode<T>* p = o.first; p; p = p->link) InsertBack(p->data); }
    Chain& operator=(const Chain& o) {
        if (this != &o) { Clear(); for (ChainNode<T>* p = o.first; p; p = p->link) InsertBack(p->data); }
        return *this;
    }
    ~Chain() { Clear(); }

    bool IsEmpty() const { return first == 0; }
    iterator Begin() { return iterator(first); }
    iterator End() { return iterator(0); }

    void InsertFront(const T& e) {
        ChainNode<T>* n = ChainNode<T>::GetNode(e);
        n->link = first; first = n;
        if (!last) last = n;
    }
    void InsertBack(const T& e) {
        ChainNode<T>* n = ChainNode<T>::GetNode(e);
        if (first) last->link = n; else first = n;
        last = n;
    }
    void DeleteFront() {
        if (!first) return;
        ChainNode<T>* t = first;
        first = first->link;
        if (!first) last = 0;
        ChainNode<T>::RetNode(t);
    }
    void Concatenate(Chain<T>& b) {           // this = this + b, b 變空
        if (!b.first) return;
        if (first) last->link = b.first; else first = b.first;
        last = b.last;
        b.first = b.last = 0;
    }
    void Reverse() {                          // 三指標法 O(n)
        ChainNode<T>* cur = first, * prev = 0;
        last = first;
        while (cur) { ChainNode<T>* nxt = cur->link; cur->link = prev; prev = cur; cur = nxt; }
        first = prev;
    }
    void Clear() {                            // O(1) 把整條鏈接回 available list
        if (first) { last->link = ChainNode<T>::av; ChainNode<T>::av = first; first = last = 0; }
    }
private:
    ChainNode<T>* first, * last;
};

// --------------------------------------------------------------- Polynomial
template <class T>
struct Term {
    T coef; int exp;
    Term(T c = T(), int e = 0) : coef(c), exp(e) {}
};

// 環狀串列 + header node（header 的 exp = -1，當作哨兵）
template <class T>
class Polynomial {
    typedef ChainNode<Term<T> > Node;
public:
    Polynomial() { head = Node::GetNode(Term<T>(0, -1)); head->link = head; }
    Polynomial(const Polynomial& a) {
        head = Node::GetNode(Term<T>(0, -1)); head->link = head;
        Node* tail = head;
        for (Node* p = a.head->link; p != a.head; p = p->link) Attach(p->data.coef, p->data.exp, tail);
    }
    ~Polynomial() {                           // O(1) 整圈（含 header）還給 available list
        Node* t = head->link; head->link = Node::av; Node::av = t; head = 0;
    }
    Polynomial& operator=(const Polynomial& a) {
        if (this != &a) { Polynomial tmp(a); swap(head, tmp.head); }
        return *this;
    }
    Polynomial operator+(const Polynomial& b) const {
        Polynomial c; Node* tail = c.head;
        Node* p = head->link, * q = b.head->link;
        while (true) {
            if (p->data.exp == q->data.exp) {
                if (p->data.exp == -1) break;         // 兩邊都回到 header，結束
                T s = p->data.coef + q->data.coef;
                if (s != T(0)) Attach(s, p->data.exp, tail);
                p = p->link; q = q->link;
            }
            else if (p->data.exp > q->data.exp) { Attach(p->data.coef, p->data.exp, tail); p = p->link; }
            else { Attach(q->data.coef, q->data.exp, tail); q = q->link; }
        }
        return c;
    }
    Polynomial operator-(const Polynomial& b) const { return *this + b.Negate(); }
    Polynomial operator*(const Polynomial& b) const {
        Polynomial result;
        for (Node* p = head->link; p != head; p = p->link) {
            Polynomial partial; Node* tail = partial.head;
            for (Node* q = b.head->link; q != b.head; q = q->link)
                Attach(p->data.coef * q->data.coef, p->data.exp + q->data.exp, tail);
            result = result + partial;
        }
        return result;
    }
    T Evaluate(const T& x) const {
        T sum = 0;
        for (Node* p = head->link; p != head; p = p->link) {
            T pw = 1; for (int i = 0; i < p->data.exp; i++) pw = pw * x;
            sum = sum + p->data.coef * pw;
        }
        return sum;
    }
    friend istream& operator>>(istream& is, Polynomial& x) {   // 先輸入項數 n，再輸入 n 組 (coef exp)，exp 遞減
        int n; T c; int e; is >> n;
        x = Polynomial(); Node* tail = x.head;
        while (n--) { is >> c >> e; Attach(c, e, tail); }
        return is;
    }
    friend ostream& operator<<(ostream& os, const Polynomial& x) {
        if (x.head->link == x.head) return os << "0";
        bool firstTerm = true;
        for (Node* p = x.head->link; p != x.head; p = p->link) {
            T c = p->data.coef; int e = p->data.exp;
            if (!firstTerm) os << (c < 0 ? " - " : " + "); else if (c < 0) os << "-";
            T a = c < 0 ? -c : c;
            if (a != T(1) || e == 0) os << a;
            if (e >= 1) os << "x";
            if (e > 1) os << "^" << e;
            firstTerm = false;
        }
        return os;
    }
private:
    Node* head;
    static void Attach(T c, int e, Node*& tail) {      // 接到尾端並保持環狀
        Node* n = Node::GetNode(Term<T>(c, e));
        n->link = tail->link;   // 指回 header
        tail->link = n; tail = n;
    }
    Polynomial Negate() const {
        Polynomial r; Node* tail = r.head;
        for (Node* p = head->link; p != head; p = p->link) Attach(-p->data.coef, p->data.exp, tail);
        return r;
    }
};

// --------------------------------------------------------------------- main
int main() {
    // Chain + Iterator
    Chain<int> x;
    for (int i = 1; i <= 5; i++) x.InsertBack(i * 10);
    x.InsertFront(5);
    Chain<int>::iterator xHere = x.Begin();
    Chain<int>::iterator xEnd = x.End();
    for (; xHere != xEnd; ++xHere) cout << *xHere << ' ';
    cout << "\n";
    x.Reverse();
    for (Chain<int>::iterator it = x.Begin(); it != x.End(); it++) cout << *it << ' ';
    cout << "\n";
    Chain<int> y; y.InsertBack(99); x.Concatenate(y);
    for (Chain<int>::iterator it = x.Begin(); it != x.End(); it++) cout << *it << ' ';
    cout << "\n";

    // Polynomial
    Polynomial<int> a, b;                 // a = 3x^3 + 2x - 1,  b = x^3 - 2x + 4
    cout << "Input a (n, then coef exp pairs): "; cin >> a;
    cout << "Input b: ";                          cin >> b;
    cout << "a     = " << a << "\nb     = " << b
        << "\na + b = " << a + b << "\na - b = " << a - b
        << "\na * b = " << a * b << "\na(2)  = " << a.Evaluate(2) << "\n";

    ChainNode<int>::FreeAvailableList();
    return 0;
}