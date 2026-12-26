#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <random>
#include <sstream>
#include <string>

using namespace std;

struct Triple {
    int row;
    int col;
    double value;
};

// 課本的節點表示法：
// 標頭節點 (head == true) 使用 next；元素節點 (head == false) 使用 triple
struct MatrixNode {
    MatrixNode *down;
    MatrixNode *right;
    bool head;
    union {
        MatrixNode *next;
        Triple triple;
    };
};

class Matrix {
    friend istream &operator>>(istream &is, Matrix &m);
    friend ostream &operator<<(ostream &os, const Matrix &m);

public:
    Matrix();
    Matrix(const Matrix &a);
    Matrix &operator=(const Matrix &a);
    ~Matrix();

    Matrix operator+(const Matrix &b) const;
    Matrix operator-(const Matrix &b) const;
    Matrix operator*(const Matrix &b) const;
    Matrix Transpose() const;

    int Rows() const { return headnode->triple.row; }
    int Cols() const { return headnode->triple.col; }

    static void ReleaseAvailableList();   // 程式結束前歸還記憶體給系統

private:
    MatrixNode *headnode;                 // 記錄列數、行數、非零項數
    static MatrixNode *av;                // available-space list (用 right 串接)

    static MatrixNode *GetNode();
    void Clear();
    Matrix AddScaled(const Matrix &b, double sign) const;

    // 依「列優先、列內行遞增」的順序建立矩陣，每加入一項只需 O(1)
    class Builder {
    public:
        Builder(Matrix &m, int rows, int cols);
        ~Builder();
        void Append(int row, int col, double value);

    private:
        Builder(const Builder &);             // 禁止複製
        Builder &operator=(const Builder &);

        Matrix &target;
        MatrixNode **heads;
        MatrixNode **rowTail;
        MatrixNode **colTail;
    };
};

MatrixNode *Matrix::av = 0;

static bool IsZero(double v) { return fabs(v) <= 1e-12; }

// ---------------- 節點管理 ----------------

MatrixNode *Matrix::GetNode() {
    if (av == 0) return new MatrixNode;
    MatrixNode *x = av;
    av = av->right;
    return x;
}

void Matrix::ReleaseAvailableList() {
    while (av != 0) {
        MatrixNode *x = av;
        av = av->right;
        delete x;
    }
}

// 將所有節點歸還 available-space list，O(rows + cols)
void Matrix::Clear() {
    if (headnode == 0) return;
    MatrixNode *x = headnode->right;      // 第一個標頭節點
    headnode->right = av;
    av = headnode;
    while (x != headnode) {
        MatrixNode *y = x->right;         // 整條環狀列串列一次接到 av
        x->right = av;
        av = y;
        x = x->next;
    }
    headnode = 0;
}

// ---------------- Builder ----------------

Matrix::Builder::Builder(Matrix &m, int rows, int cols) : target(m) {
    target.Clear();
    int p = max(rows, cols);

    MatrixNode *h = GetNode();
    h->head = false;
    h->triple.row = rows;
    h->triple.col = cols;
    h->triple.value = 0;
    h->down = h;
    h->right = h;
    target.headnode = h;

    heads = new MatrixNode *[p];
    rowTail = new MatrixNode *[p];
    colTail = new MatrixNode *[p];

    for (int i = 0; i < p; i++) {
        MatrixNode *x = GetNode();
        x->head = true;
        x->right = x->down = x;
        heads[i] = rowTail[i] = colTail[i] = x;
    }
    for (int i = 0; i < p; i++)
        heads[i]->next = (i + 1 < p) ? heads[i + 1] : h;
    if (p > 0) h->right = heads[0];
}

Matrix::Builder::~Builder() {
    delete[] heads;
    delete[] rowTail;
    delete[] colTail;
}

void Matrix::Builder::Append(int row, int col, double value) {
    if (IsZero(value)) return;
    MatrixNode *x = GetNode();
    x->head = false;
    x->triple.row = row;
    x->triple.col = col;
    x->triple.value = value;

    x->right = heads[row];                // 接到第 row 列尾端
    rowTail[row]->right = x;
    rowTail[row] = x;

    x->down = heads[col];                 // 接到第 col 行尾端
    colTail[col]->down = x;
    colTail[col] = x;

    target.headnode->triple.value += 1;
}

// ---------------- 建構、複製、指定、解構 ----------------

Matrix::Matrix() : headnode(0) {
    Builder builder(*this, 0, 0);
}

Matrix::Matrix(const Matrix &a) : headnode(0) {
    Builder builder(*this, a.Rows(), a.Cols());
    MatrixNode *h = a.headnode->right;
    for (int i = 0; i < a.Rows(); i++, h = h->next)
        for (MatrixNode *x = h->right; x != h; x = x->right)
            builder.Append(i, x->triple.col, x->triple.value);
}

Matrix &Matrix::operator=(const Matrix &a) {
    if (this != &a) {
        Matrix temp(a);
        swap(headnode, temp.headnode);    // 舊節點由 temp 的解構子回收
    }
    return *this;
}

Matrix::~Matrix() { Clear(); }

// ---------------- 輸入、輸出 ----------------

// 第一行：rows cols；之後每行：row col value (索引從 0 開始)
// 遇到空白行或檔案結尾代表矩陣結束
istream &operator>>(istream &is, Matrix &m) {
    string line;
    do {
        if (!getline(is, line)) return is;
    } while (line.find_first_not_of(" \t\r") == string::npos);

    int rows, cols;
    istringstream first(line);
    if (!(first >> rows >> cols) || rows < 0 || cols < 0) {
        is.setstate(ios::failbit);
        return is;
    }

    Matrix temp;
    {
        Matrix::Builder builder(temp, rows, cols);
        int lastRow = -1, lastCol = -1;

        while (getline(is, line)) {
            if (line.find_first_not_of(" \t\r") == string::npos) break;

            istringstream in(line);
            int r, c;
            double v;
            bool ok = static_cast<bool>(in >> r >> c >> v);
            ok = ok && r >= 0 && r < rows && c >= 0 && c < cols && isfinite(v);
            ok = ok && (r > lastRow || (r == lastRow && c > lastCol));
            if (!ok) {
                cerr << "輸入錯誤（格式、範圍或順序）：" << line << '\n';
                is.setstate(ios::failbit);
                return is;
            }
            builder.Append(r, c, v);
            lastRow = r;
            lastCol = c;
        }
    }
    // 讀到檔案結尾是正常結束，只保留 eofbit
    if (is.eof() && !is.bad()) is.clear(ios::eofbit);
    swap(m.headnode, temp.headnode);
    return is;
}

ostream &operator<<(ostream &os, const Matrix &m) {
    streamsize old = os.precision(12);
    os << m.Rows() << ' ' << m.Cols() << '\n';
    MatrixNode *h = m.headnode->right;
    for (int i = 0; i < m.Rows(); i++, h = h->next)
        for (MatrixNode *x = h->right; x != h; x = x->right)
            os << i << ' ' << x->triple.col << ' ' << x->triple.value << '\n';
    os.precision(old);
    return os;
}

// ---------------- 矩陣運算 ----------------

// 回傳 *this + sign * b，逐列合併
Matrix Matrix::AddScaled(const Matrix &b, double sign) const {
    Matrix result;
    if (Rows() != b.Rows() || Cols() != b.Cols()) {
        cerr << "維度不符，無法加減，回傳 0x0 矩陣\n";
        return result;
    }
    Builder builder(result, Rows(), Cols());
    MatrixNode *ha = headnode->right;
    MatrixNode *hb = b.headnode->right;

    for (int i = 0; i < Rows(); i++, ha = ha->next, hb = hb->next) {
        MatrixNode *x = ha->right;
        MatrixNode *y = hb->right;
        while (x != ha || y != hb) {
            int cx = (x != ha) ? x->triple.col : Cols();
            int cy = (y != hb) ? y->triple.col : Cols();
            int c = min(cx, cy);
            double v = 0;
            if (cx == c) { v += x->triple.value; x = x->right; }
            if (cy == c) { v += sign * y->triple.value; y = y->right; }
            builder.Append(i, c, v);
        }
    }
    return result;
}

Matrix Matrix::operator+(const Matrix &b) const { return AddScaled(b, 1.0); }

Matrix Matrix::operator-(const Matrix &b) const { return AddScaled(b, -1.0); }

// A 的第 i 列與 B 的第 j 行做內積
Matrix Matrix::operator*(const Matrix &b) const {
    Matrix result;
    if (Cols() != b.Rows()) {
        cerr << "維度不符，無法相乘，回傳 0x0 矩陣\n";
        return result;
    }
    Builder builder(result, Rows(), b.Cols());
    MatrixNode *ha = headnode->right;

    for (int i = 0; i < Rows(); i++, ha = ha->next) {
        if (ha->right == ha) continue;            // 空列
        MatrixNode *hb = b.headnode->right;
        for (int j = 0; j < b.Cols(); j++, hb = hb->next) {
            MatrixNode *x = ha->right;            // 沿 A 的列走
            MatrixNode *y = hb->down;             // 沿 B 的行走
            double sum = 0;
            while (x != ha && y != hb) {
                if (x->triple.col < y->triple.row) {
                    x = x->right;
                } else if (x->triple.col > y->triple.row) {
                    y = y->down;
                } else {
                    sum += x->triple.value * y->triple.value;
                    x = x->right;
                    y = y->down;
                }
            }
            builder.Append(i, j, sum);
        }
    }
    return result;
}

// 依序走訪原矩陣的每一行，即為轉置矩陣的每一列
Matrix Matrix::Transpose() const {
    Matrix result;
    Builder builder(result, Cols(), Rows());
    MatrixNode *h = headnode->right;
    for (int j = 0; j < Cols(); j++, h = h->next)
        for (MatrixNode *x = h->down; x != h; x = x->down)
            builder.Append(j, x->triple.row, x->triple.value);
    return result;
}

// ---------------- 主程式 ----------------

// 從鍵盤讀取矩陣，輸入錯誤時可重新輸入；輸入結束 (EOF) 時回傳 false
static bool Input(Matrix &m, const char *name) {
    while (true) {
        cout << "請輸入矩陣 " << name << "（第一行 rows cols，之後 row col value，空白行結束）\n";
        if (cin >> m) return true;
        if (cin.eof()) return false;

        cin.clear();
        string rest;                      // 丟掉剩下的錯誤資料，直到空白行
        while (getline(cin, rest) && rest.find_first_not_of(" \t\r") != string::npos) {}
        cout << "輸入有誤，請重新輸入整個矩陣\n";
    }
}

static bool Load(Matrix &m, const char *name, const char *filename) {
    if (filename == 0) return Input(m, name);
    ifstream file(filename);
    if (!file || !(file >> m)) {
        cerr << "無法讀取檔案：" << filename << '\n';
        return false;
    }
    return true;
}

static void ShowMenu() {
    cout << "\n========== 選單 ==========\n"
         << " 1. A + B\n"
         << " 2. A - B\n"
         << " 3. A * B\n"
         << " 4. A 的轉置\n"
         << " 5. B 的轉置\n"
         << " 6. 顯示 A 和 B\n"
         << " 7. 重新輸入 A 和 B\n"
         << " 8. 測試複製建構與指定運算\n"
         << " 0. 結束程式\n"
         << "請選擇：";
}

static int Run(int argc, char *argv[]) {
    Matrix a, b;
    if (!Load(a, "A", argc > 2 ? argv[1] : 0)) return EXIT_FAILURE;
    if (!Load(b, "B", argc > 2 ? argv[2] : 0)) return EXIT_FAILURE;

    string line;
    while (true) {
        ShowMenu();
        if (!getline(cin, line)) break;
        if (line.find_first_not_of(" \t\r") == string::npos) continue;

        istringstream in(line);
        int choice;
        string extra;
        if (!(in >> choice) || (in >> extra)) choice = -1;
        if (choice == 0) break;

        bool sameSize = a.Rows() == b.Rows() && a.Cols() == b.Cols();

        switch (choice) {
        case 1:
        case 2:
            if (!sameSize)
                cout << "A 與 B 維度不同，無法加減\n";
            else if (choice == 1)
                cout << "\nA + B =\n" << a + b;
            else
                cout << "\nA - B =\n" << a - b;
            break;
        case 3:
            if (a.Cols() != b.Rows())
                cout << "A 的行數不等於 B 的列數，無法相乘\n";
            else
                cout << "\nA * B =\n" << a * b;
            break;
        case 4:
            cout << "\nTranspose(A) =\n" << a.Transpose();
            break;
        case 5:
            cout << "\nTranspose(B) =\n" << b.Transpose();
            break;
        case 6:
            cout << "\nA =\n" << a << "\nB =\n" << b;
            break;
        case 7:
            if (!Input(a, "A") || !Input(b, "B")) return EXIT_FAILURE;
            break;
        case 8: {
            Matrix copy(a);
            cout << "\n複製建構 copy(A) =\n" << copy;
            copy = b;
            cout << "\n指定運算 copy = B =\n" << copy;
            break;
        }
        default:
            cout << "沒有這個選項，請輸入 0 到 8\n";
        }
    }
    cout << "程式結束\n";
    return EXIT_SUCCESS;
}

int main(int argc, char *argv[]) {
    int status = Run(argc, argv);         // Run 結束時所有矩陣已解構
    Matrix::ReleaseAvailableList();
    return status;
}
