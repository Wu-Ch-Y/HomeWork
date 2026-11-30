// DS Homework 3: ChainNode / Chain / ChainIterator / Polynomial(circular list)
#include <iostream>
#include <utility>
using namespace std;

template <class T> class Chain;
template <class T> class ChainIterator;
template <class T> class Polynomial;

// ---------------------------------------------------------------- ChainNode
template <class T>
class ChainNode {
    friend class Chain<T>;
    friend class ChainIterator<T>;
    template <class U> friend class Polynomial;   // 讓 Polynomial 能直接操作節點
public:
    ChainNode(const T& d = T(), ChainNode<T>* l = 0) : data(d), link(l) {}
private:
    T data;
    ChainNode<T>* link;
};

// ------------------------------------------------------------ ChainIterator
template <class T>
class ChainIterator {
public:
    ChainIterator(ChainNode<T>* startNode = 0) : current(startNode) {}
    T& operator*()  const { return current->data; }
    T* operator->() const { return &current->data; }
    ChainIterator& operator++()    { current = current->link; return *this; } // 前置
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
    iterator End()   { return iterator(0); }

    void InsertFront(const T& e) {
        ChainNode<T>* n = new ChainNode<T>(e, first);
        first = n;
        if (!last) last = n;
    }
    void InsertBack(const T& e) {
        ChainNode<T>* n = new ChainNode<T>(e);
        if (first) last->link = n; else first = n;
        last = n;
    }
    void DeleteFront() {
        if (!first) return;
        ChainNode<T>* t = first;
        first = first->link;
        if (!first) last = 0;
        delete t;
    }
    void Concatenate(Chain<T>& b) {           // this = this + b, b 變空
        if (!b.first) return;
        if (first) last->link = b.first; else first = b.first;
        last = b.last;
        b.first = b.last = 0;
    }
    void Reverse() {                          // 三指標法 O(n)
        ChainNode<T>*cur = first, *prev = 0;
        last = first;
        while (cur) { ChainNode<T>* nxt = cur->link; cur->link = prev; prev = cur; cur = nxt; }
        first = prev;
    }
    void Clear() {                            // 逐點 delete, O(n)
        while (first) { ChainNode<T>* t = first->link; delete first; first = t; }
        last = 0;
    }
private:
    ChainNode<T> *first, *last;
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
    Polynomial() { head = new Node(Term<T>(0, -1)); head->link = head; }
    Polynomial(const Polynomial& a) {
        head = new Node(Term<T>(0, -1)); head->link = head;
        Node* tail = head;
        for (Node* p = a.head->link; p != a.head; p = p->link) Attach(p->data.coef, p->data.exp, tail);
    }
    ~Polynomial() {                           // 走一圈逐點 delete, O(m)
        Node* p = head->link;
        while (p != head) { Node* t = p->link; delete p; p = t; }
        delete head;
    }
    Polynomial& operator=(const Polynomial& a) {
        if (this != &a) { Polynomial tmp(a); swap(head, tmp.head); }
        return *this;
    }
    Polynomial operator+(const Polynomial& b) const {
        Polynomial c; Node* tail = c.head;
        Node *p = head->link, *q = b.head->link;
        while (true) {
            if (p->data.exp == q->data.exp) {
                if (p->data.exp == -1) break;         // 兩邊都回到 header，結束
                T s = p->data.coef + q->data.coef;
                if (s != T(0)) Attach(s, p->data.exp, tail);
                p = p->link; q = q->link;
            } else if (p->data.exp > q->data.exp) { Attach(p->data.coef, p->data.exp, tail); p = p->link; }
            else                                  { Attach(q->data.coef, q->data.exp, tail); q = q->link; }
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
    friend istream& operator>>(istream& is, Polynomial& x) {   // 先輸入項數 n，再輸入 n 組 (coef exp)；順序不拘，同次項自動合併
        int n = 0;
        if (!(is >> n)) return is;
        x = Polynomial();
        for (int i = 0; i < n; i++) {
            T c; int e;
            if (!(is >> c >> e)) return is;                 // 讀取失敗：保留 failbit 讓呼叫端判斷
            if (e < 0) { cerr << "exponent must be >= 0, term ignored\n"; continue; }
            x.NewTerm(c, e);
        }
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
        Node* n = new Node(Term<T>(c, e), tail->link);   // 新節點指回 header
        tail->link = n; tail = n;
    }
    void NewTerm(T c, int e) {                         // 依指數遞減插入；同次項合併；係數變 0 則刪除
        if (c == T(0)) return;
        Node* prev = head;
        while (prev->link != head && prev->link->data.exp > e) prev = prev->link;
        Node* cur = prev->link;
        if (cur != head && cur->data.exp == e) {
            cur->data.coef = cur->data.coef + c;
            if (cur->data.coef == T(0)) { prev->link = cur->link; delete cur; }
        } else {
            Node* n = new Node(Term<T>(c, e), cur);
            prev->link = n;
        }
    }
    Polynomial Negate() const {
        Polynomial r; Node* tail = r.head;
        for (Node* p = head->link; p != head; p = p->link) Attach(-p->data.coef, p->data.exp, tail);
        return r;
    }
};

// --------------------------------------------------------------------- main
template <class T>
void Print(Chain<T>& c) {
    for (typename Chain<T>::iterator it = c.Begin(); it != c.End(); ++it) cout << *it << ' ';
    cout << "\n";
}

int main() {
    // ---- Part 1: Chain 與 ChainIterator ----
    cout << "===== Chain / ChainIterator =====\n";
    Chain<int> x;
    for (int i = 1; i <= 5; i++) x.InsertBack(i * 10);
    x.InsertFront(5);
    Chain<int>::iterator xHere = x.Begin();
    Chain<int>::iterator xEnd  = x.End();
    cout << "x            : ";
    for (; xHere != xEnd; ++xHere) cout << *xHere << ' ';
    cout << "\n";
    x.Reverse();               cout << "Reverse      : "; Print(x);
    Chain<int> y; y.InsertBack(99); y.InsertBack(100);
    x.Concatenate(y);          cout << "Concatenate  : "; Print(x);
    cout << "y is empty   : " << (y.IsEmpty() ? "yes" : "no") << "\n";
    x.DeleteFront();           cout << "DeleteFront  : "; Print(x);
    Chain<int> z(x);           z.InsertBack(-1);
    cout << "copy z       : "; Print(z);
    cout << "x unchanged  : "; Print(x);
    Chain<int> e; e.Reverse(); e.DeleteFront();
    cout << "empty chain  : " << (e.IsEmpty() ? "OK" : "error") << "\n";

    // ---- Part 2: Polynomial (circular list) ----
    cout << "\n===== Polynomial =====\n";
    Polynomial<int> a, b;
    cout << "A (n, then n pairs of: coef exp): "; cin >> a;
    cout << "B: ";                                  cin >> b;
    int xv; cout << "x: "; cin >> xv;
    if (!cin) { cout << "\ninput format error\n"; return 1; }
    cout << "A(x)   = " << a << "\nB(x)   = " << b
         << "\nA + B  = " << a + b << "\nA - B  = " << a - b
         << "\nA * B  = " << a * b << "\nA(" << xv << ") = " << a.Evaluate(xv) << "\n";

    return 0;
}
