41443110 四資工一甲 吳承洋
-
作業三:Chain 與環狀串列多項式
-
1.解題說明
-
**問題描述:**

依序實作 `ChainNode<T>`、`Chain<T>`、`ChainIterator<T>`,再用環狀串列做 `Polynomial<T>`,最後做 Available List(加分)。

* `ChainNode<T>`:存 `data` 和 `link`,設 private,用 friend 開放給 Chain、ChainIterator、Polynomial。
* `Chain<T>`:有 `first`、`last`。提供 `InsertFront`、`InsertBack`、`DeleteFront`、`Concatenate`、`Reverse`、`Begin`、`End`,以及拷貝建構子、`operator=`、解構子。
* `ChainIterator<T>`:重載 `*`、`->`、前置/後置 `++`、`==`、`!=`,讓題目的 `Chain<int>::iterator xHere = x.Begin();` 這種寫法可以用。
* `Polynomial<T>`:每項是 `Term{coef, exp}`,依指數由大到小串成環狀,另外有一個 header node。支援 `+`、`-`、`*`、`<<`、`>>`、`Evaluate`。
* Available List:用不到的節點收進 `av`,要新節點時先從 `av` 拿。

**解題策略:**

1. Chain 同時存 `first` 和 `last`,`InsertBack` 和 `Concatenate` 都是 O(1)。
2. `End()` 回傳 `iterator(0)`。`++` 走過最後一個節點後 `current` 就是 0,剛好等於 `End()`。
3. `Reverse` 用 `prev / cur / next` 三個指標,掃一次就好。
4. 多項式用 header node 當哨兵,`exp = -1`。加法時兩個指標各自往前,同時走回 header 就結束,不用另外處理某一邊先走完。空多項式就是 `head->link == head`。
5. 加法是雙指標合併,指數相同就係數相加(和為 0 不新增)。乘法是左邊每一項乘右邊整個多項式,得到部分積後再用加法累加。
6. Available List:`GetNode` 先看 `av` 有沒有節點,有就重用。`Clear()` 和多項式的解構子把整條串列一次接回 `av`,只改幾個指標,O(1)。環狀串列的作法是 `t = head->link; head->link = av; av = t;`,連 header 一起收回去。
7. `cin >> p` 先讀項數 n,再讀 n 組 `係數 指數`。順序不限,用 `NewTerm` 依指數插入,同次項會合併。

2.程式實作
-
```cpp
// DS Homework 3: ChainNode / Chain / ChainIterator / Polynomial(circular list) / Available List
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

    // ---- Available list (bonus)：把用過的節點回收，下次 GetNode 先拿回收的 ----
    static ChainNode<T>* GetNode(const T& d) {
        ChainNode<T>* x;
        if (av) { x = av; av = av->link; x->data = d; x->link = 0; }
        else      { x = new ChainNode<T>(d); allocated++; }
        return x;
    }
    static void RetNode(ChainNode<T>*& x) {   // 回收單一節點，O(1)
        x->link = av; av = x; x = 0;
    }
    static void FreeAvailableList() {         // 程式結束前真正 delete
        while (av) { ChainNode<T>* t = av->link; delete av; av = t; }
    }
    static int Allocated() { return allocated; }   // 累計真正 new 過幾個節點
private:
    T data;
    ChainNode<T>* link;
    static ChainNode<T>* av;
    static int allocated;
};
template <class T> ChainNode<T>* ChainNode<T>::av = 0;
template <class T> int ChainNode<T>::allocated = 0;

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
        ChainNode<T>*cur = first, *prev = 0;
        last = first;
        while (cur) { ChainNode<T>* nxt = cur->link; cur->link = prev; prev = cur; cur = nxt; }
        first = prev;
    }
    void Clear() {                            // O(1) 把整條鏈接回 available list
        if (first) { last->link = ChainNode<T>::av; ChainNode<T>::av = first; first = last = 0; }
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
        Node* n = Node::GetNode(Term<T>(c, e));
        n->link = tail->link;   // 指回 header
        tail->link = n; tail = n;
    }
    void NewTerm(T c, int e) {                         // 依指數遞減插入；同次項合併；係數變 0 則刪除
        if (c == T(0)) return;
        Node* prev = head;
        while (prev->link != head && prev->link->data.exp > e) prev = prev->link;
        Node* cur = prev->link;
        if (cur != head && cur->data.exp == e) {
            cur->data.coef = cur->data.coef + c;
            if (cur->data.coef == T(0)) { prev->link = cur->link; Node::RetNode(cur); }
        } else {
            Node* n = Node::GetNode(Term<T>(c, e));
            n->link = cur; prev->link = n;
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

    // ---- Part 2: Available list ----
    cout << "\n===== Available List =====\n";
    {
        Chain<int> c;
        for (int i = 0; i < 1000; i++) c.InsertBack(i);
        int base = ChainNode<int>::Allocated();
        for (int i = 0; i < 1000; i++) c.InsertBack(i);
        cout << "build 1000 nodes          : new called " << ChainNode<int>::Allocated() - base << " times\n";
        c.Clear();
        base = ChainNode<int>::Allocated();
        for (int i = 0; i < 1000; i++) c.InsertBack(i);
        cout << "Clear() and build again   : new called " << ChainNode<int>::Allocated() - base << " times\n";
    }

    // ---- Part 3: Polynomial (circular list) ----
    cout << "\n===== Polynomial =====\n";
    Polynomial<int> a, b;
    cout << "A (n, then n pairs of: coef exp): "; cin >> a;
    cout << "B: ";                                  cin >> b;
    int xv; cout << "x: "; cin >> xv;
    if (!cin) { cout << "\ninput format error\n"; return 1; }
    cout << "A(x)   = " << a << "\nB(x)   = " << b
         << "\nA + B  = " << a + b << "\nA - B  = " << a - b
         << "\nA * B  = " << a * b << "\nA(" << xv << ") = " << a.Evaluate(xv) << "\n";

    ChainNode<int>::FreeAvailableList();
    ChainNode<Term<int> >::FreeAvailableList();
    return 0;
}
```

3.效能分析
-

Chain 有 n 個節點。多項式 A 有 m 項、B 有 n 項,乘法結果有 k 項。

**Chain / ChainIterator**

|操作|時間|空間|說明|
|---|---|---|---|
|`InsertFront / InsertBack / DeleteFront`|O(1)|O(1)|有 `last`,不用走訪|
|`Concatenate`|O(1)|O(1)|只改 `last->link`|
|`Reverse`|O(n)|O(1)|掃一次,用 3 個指標|
|拷貝建構子 / `operator=`|O(n)|O(n)|逐節點複製|
|`Clear` / 解構子|O(1)|O(1)|整條接回 `av`(逐點 `delete` 是 O(n))|
|`Begin / End / ++ / *`|O(1)|O(1)||

**Polynomial**

|操作|時間|空間|說明|
|---|---|---|---|
|`NewTerm`|O(m)|O(1)|從 header 往後找位置|
|`+`、`-`|O(m+n)|O(m+n)|雙指標合併,每個節點看一次|
|`*`|O(m·(n+k))|O(n+k)|m 次「部分積 O(n) + 累加 O(k+n)」,最壞 k = m·n|
|`Evaluate`|O(m·e)|O(1)|e 是最高指數,x^exp 用連乘|
|`>>`|O(n²)|O(n)|每項呼叫一次 `NewTerm`|
|`<<`|O(m)|O(1)|走一圈|
|解構子|O(1)|O(1)|整圈接回 `av`|

**Available List 實測**

先建 1000 個節點,`Clear()` 後再建 1000 個節點,記錄真正呼叫 `new` 的次數:

|階段|`new` 次數|
|---|---|
|第一次建 1000 個節點|1000|
|`Clear()` 後再建 1000 個節點|0|

空間上每個節點只多一個指標,整體 O(n)。每個多項式多一個 header。

4.測試與驗證
-

編譯與執行:

```
g++ -std=c++11 -Wall -Wextra -g -fsanitize=address,undefined -o hw3 hw3.cpp
./hw3
```

前半段固定測 Chain 和 Available List,後半段輸入兩個多項式 A、B 和 x。輸入格式:先輸入項數,再輸入每項「係數 指數」,例如 `3  3 2  2 1  1 0` 代表 3x^2+2x+1。

**Chain / ChainIterator / Available List 輸出**

```
===== Chain / ChainIterator =====
x            : 5 10 20 30 40 50 
Reverse      : 50 40 30 20 10 5 
Concatenate  : 50 40 30 20 10 5 99 100 
y is empty   : yes
DeleteFront  : 40 30 20 10 5 99 100 
copy z       : 40 30 20 10 5 99 100 -1 
x unchanged  : 40 30 20 10 5 99 100 
empty chain  : OK

===== Available List =====
build 1000 nodes          : new called 1000 times
Clear() and build again   : new called 0 times
```

|#|測試目的|結果|
|---|---|---|
|C1|`InsertFront` + `InsertBack` + iterator 走訪|`5 10 20 30 40 50`,正確|
|C2|`Reverse`|`50 40 30 20 10 5`,正確|
|C3|`Concatenate`|99、100 接在後面,y 變空,正確|
|C4|`DeleteFront`|50 被刪掉,正確|
|C5|拷貝建構子是深層複製|z 加 -1 後 x 沒變,正確|
|C6|空串列 `Reverse`、`DeleteFront`|沒有當機,正確|
|C7|Available List|重建 1000 節點 `new` 為 0 次,正確|

**Polynomial 測試**

|#|測試目的|輸入 A / B / x|輸出|手算|結果|
|---|---|---|---|---|---|
|1|一般情況|3x^2+2x+1 / x^2-2x+4 / 2|A+B=4x^2+5;A-B=2x^2+4x-3;A*B=3x^4-4x^3+9x^2+6x+4;A(2)=17|2x 與 -2x 抵銷;A(2)=12+4+1|正確|
|2|相加完全抵銷|x^2+1 / -x^2-1 / 3|A+B=0;A*B=-x^4-2x^2-1;A(3)=10|(x^2+1)(-x^2-1)=-(x^2+1)^2;A(3)=9+1|正確|
|3|零多項式|0 / 5x^3+2x / 2|A+B=5x^3+2x;A*B=0;A(2)=0|0+B=B;0*B=0|正確|
|4|亂序輸入、同次項合併|`4  1 0  2 3  4 3  -1 1` / 1 / 2|A=6x^3-x+1;A+B=6x^3-x+2;A*B=6x^3-x+1;A(2)=47|2x^3+4x^3=6x^3;A(2)=48-2+1|正確|
|5|負係數、係數為 ±1|-x^2+x-1 / -x+1 / 2|A+B=-x^2;A*B=x^3-2x^2+2x-1;A(2)=-3|(-x^2+x-1)(-x+1) 展開|正確|
|6|負指數|`2  3 3  -1 -1` / 2x / 2|顯示 `exponent must be >= 0, term ignored`;A=3x^3;A*B=6x^4|指數須為非負整數|正確|
|7|大指數(稀疏)|3x^100+1+1 / x^100-3 / 1|A=3x^100+2;A*B=3x^200-7x^100-6;A(1)=5|(3x^100+2)(x^100-3) 展開|正確|
|8|輸入格式錯誤|`abc`|顯示 `input format error` 並結束||正確|

測試 1 的完整輸出:

```
A(x)   = 3x^2 + 2x + 1
B(x)   = x^2 - 2x + 4
A + B  = 4x^2 + 5
A - B  = 2x^2 + 4x - 3
A * B  = 3x^4 - 4x^3 + 9x^2 + 6x + 4
A(2) = 17
```

**記憶體檢查**

用 `-fsanitize=address,undefined` 編譯,跑完以上所有測資,AddressSanitizer 和 UndefinedBehaviorSanitizer 都沒有回報錯誤。程式結束前呼叫 `FreeAvailableList()`,也沒有記憶體洩漏。

5.申論以及開發報告
-

**為什麼 Chain 要多存 `last`?**

只存 `first` 的話,`InsertBack` 和 `Concatenate` 都要從頭走到尾,是 O(n)。多存 `last` 之後變 O(1)。代價是每個會改到尾端的操作都要同步維護 `last`,`DeleteFront` 刪到空、`Reverse`、`Concatenate` 都要處理。

**為什麼多項式要 header node 和環狀串列?**

沒有 header 的話,空多項式和插入在最前面都要當特例。有 header 之後,每一項都有前一個節點可以接,空多項式就是 `head->link == head`。header 的 `exp = -1` 當哨兵,加法只要判斷兩邊指數是否同時為 -1 就能結束。環狀串列則讓回收變簡單,改兩個指標就能把整個多項式還給 `av`。

**為什麼要 Available List?**

`new` 和 `delete` 比改指標慢很多。多項式的加乘會產生很多暫時物件,例如乘法的部分積,每次都配置再釋放很浪費。實測第二次建 1000 個節點完全不用 `new`。

**為什麼要自己寫拷貝建構子、`operator=`、解構子?**

類別裡有指標,預設的複製只會複製指標,兩個物件會共用同一批節點,解構時重複釋放。這裡全部做深層複製。`Polynomial::operator=` 用「複製一份暫存物件再交換」,自我賦值也沒問題。

**實作時容易卡住的地方**

1. `Reverse` 要在迴圈前先設 `last = first`,否則反轉後 `last` 會指到錯的節點。
2. `DeleteFront` 刪掉最後一個節點時,要把 `last` 設回 0,否則 `last` 變成懸空指標。
3. `Concatenate` 要處理 `this` 為空和 `b` 為空兩種情況。
4. class template 的 static 成員(`av`、`allocated`)要在 class 外面另外定義。
5. `Chain` 的 `Clear()` 要直接動 `av`,所以 `av` 設成 private 後要靠 friend 才能存取。`Polynomial` 也要能存取節點,所以 `ChainNode` 用 `template <class U> friend class Polynomial;` 對所有型別開放。
6. 回收環狀串列時,空多項式的 `head->link` 就是 `head` 自己。`t = head->link; head->link = av; av = t;` 這個寫法剛好也能處理,不用另外判斷。
7. `operator>>` 一開始我假設使用者會依指數由大到小輸入,亂序輸入就會出現 `2x^3 + 4x^3 - x` 這種沒合併的結果。後來加了 `NewTerm`,輸入時依指數插入並合併。
8. 用 UBSan 跑大指數測資時,`Polynomial<int>` 的 `Evaluate` 在 x^100 會 int 溢位。這是型別本身的限制,所以測試 7 的 x 取 1。

**已知限制**

1. `Polynomial<int>` 的 `Evaluate` 遇到 x^exp 超出 int 範圍會溢位。
2. 用 `double` 時,`coef == 0` 是浮點數相等比較,運算後可能留下很小的非零係數。
3. `Evaluate` 用連乘算次方,最高指數很大時慢,可以改成 Horner 法。

**心得**

這份作業的難點在指標操作。每個函式的主要邏輯都不長,但空串列、只有一個節點這類邊界情況很容易漏。所以測試刻意包含空串列、結果為 0、亂序輸入這些案例。用 sanitizer 編譯執行也很有用,可以快速確認沒有記憶體錯誤和未定義行為,並且抓到 `int` 溢位的問題。
