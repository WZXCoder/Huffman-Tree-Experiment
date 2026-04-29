#include<iostream>
#include<stdlib.h>
#include<string.h>
#include<cstring>
#include<cstdio>
#include<limits>
using namespace std;

typedef struct TreeNode { //哈夫曼树节点
    char data; //数据域
    int weight;//权值
    struct TreeNode * lchild, * rchild, *parent; //左右孩子指针
} TreeNode, *P_Node;

struct Code { //字符集编码元素结构
    char data;//该编码所代表的字符
    char subcode[1000];//编码
    int length;//编码长度
};

int n = 0; //字符集大小
Code *hfm_code = NULL;//字符集编码
P_Node* nodes;//存放哈夫曼树各节点地址
P_Node T = NULL; //哈夫曼根节点
char* TextCode;//文本编码
char* decode;//解码
char text[10000] = {0}; //文本

void writeTreeToFile(TreeNode *node, FILE *fp) {//将树写入文件
    if (node == NULL) {
        fprintf(fp, "# ");
    } else {
        fprintf(fp, "%c %d ", node->data, node->weight);
        writeTreeToFile(node->lchild, fp);
        writeTreeToFile(node->rchild, fp);
    }
}

static int skip_ws(FILE *fp) {
    int c;
    do {
        c = fgetc(fp);
    } while (c == ' ' || c == '\n' || c == '\r' || c == '\t');
    return c;
}

TreeNode* readTreeFromFile(FILE *fp) {
    if (!fp) return NULL;
    int c = skip_ws(fp);
    if (c == EOF) return NULL;
    if (c == '#') return NULL;
    int weight;
    if (fscanf(fp, "%d", &weight) != 1) return NULL;
    P_Node node = (P_Node)malloc(sizeof(TreeNode));
    node->data = (char)c;
    node->weight = weight;
    node->parent = NULL;
    node->lchild = readTreeFromFile(fp);
    node->rchild = readTreeFromFile(fp);
    return node;
}

Code *hfm_encoding(int n) { //字符集编码
    Code *ans = (Code*)malloc(sizeof(Code) * n); //为字符集编码申请空间
    for (int i = 0; i < n; i++) {
        ans[i].data = nodes[i]->data;
        ans[i].length = 0;
        ans[i].subcode[0] = 0;
    }//初始化
    char temp[10000] = {0};
    for (int i = 0; i < n; i++) {
        P_Node cur = nodes[i];
        P_Node pa = cur->parent;
        while (pa) {
            if (cur == pa->lchild) {
                ans[i].subcode[ans[i].length++] = '0';
            } else if (cur == pa->rchild) {
                ans[i].subcode[ans[i].length++] = '1';
            }
            ans[i].subcode[ans[i].length] = 0;
            cur = pa;
            pa = cur->parent;
        }
        strcpy(temp, ans[i].subcode);
        for (int j = 0; j < ans[i].length; j++) {
            ans[i].subcode[j] = temp[ans[i].length - j - 1];
        }//借助临时字符串反转subcode字符串，使之顺序为可读
    }
    FILE *fp = fopen("hfm_code.txt", "w");
    if (fp) {
        for (int i = 0; i < n; i++) {
            fprintf(fp, "%c %s ", ans[i].data, ans[i].subcode);
        }
        fclose(fp);
    }
    return ans;
}

P_Node CreatTree(int n) { //I 建立哈夫曼树以及生成字符集编码
    if (n <= 0) return NULL;
    nodes = (P_Node*)malloc(sizeof(P_Node) * (2 * n - 1)); //申请2n-1个空间
    for (int i = 0; i < 2 * n - 1; i++) {
        nodes[i] = (P_Node)malloc(sizeof(TreeNode));
        nodes[i]->data = 'O';
        nodes[i]->lchild = NULL;
        nodes[i]->rchild = NULL;
        nodes[i]->parent = NULL;
        nodes[i]->weight = 0;
    }
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    cout << "请输入字符串：";
    cin.getline(text, sizeof(text));
    FILE* fp = fopen("tobetrans.txt", "w"); //打开tobetrans.txt文件
    if (fp) {
        fprintf(fp, "%s", text);
        fclose(fp);
    }
    for (int i = 0; i < n; i++) {//输入字符及其权值
        cout << "请输入字符：";
        cin >> nodes[i]->data;
        cout << "请输入权值：";
        // 循环直到输入有效的正整数权值
        while (!(cin >> nodes[i]->weight) || nodes[i]->weight <= 0) {
            cout << "权值必须为正整数，请重新输入该字符的权值：";
            cin.clear(); // 清除错误标志
            cin.ignore(numeric_limits<streamsize>::max(), '\n'); // 丢弃无效输入
        }
    }

    //★ 检测文本字符串中的字符是否都在字符集中
    bool charSetValid = true;
    for (size_t ti = 0; ti < strlen(text); ti++) {
        if (text[ti] == '\n' || text[ti] == '\r') continue; // 忽略换行符
        bool found = false;
        for (int j = 0; j < n; j++) {
            if (nodes[j]->data == text[ti]) {
                found = true;
                break;
            }
        }
        if (!found) {
            printf("警告：文本中的字符'%c'不在字符集中，可能导致编码/译码错误。\n", text[ti]);
            charSetValid = false;
        }
    }
    if (!charSetValid) {
        printf("提示：请确保待编码文本中的所有字符都包含在字符集中，否则编码将不完整。\n");
    }

    P_Node min1, min2;
    if (n == 1) {
        fp = fopen("hfmtree.txt", "w");
        if (fp) {
            writeTreeToFile(nodes[0], fp);
            fclose(fp);
        }
        if (hfm_code) {
            free(hfm_code);
            hfm_code = NULL;
        }
        hfm_code = hfm_encoding(n);
        return nodes[0];
    }
    for (int i = n; i < 2 * n - 1; i++) { //合成子树
        min1 = NULL, min2 = NULL;
        for (int j = 0; j < i; j++) {
            if (nodes[j]->parent == NULL) {
                if (min1 == NULL || min1->weight > nodes[j]->weight) {
                    min2 = min1;
                    min1 = nodes[j];
                } else if (min2 == NULL || min2->weight > nodes[j]->weight) {
                    min2 = nodes[j];
                }
            }
        }
        if (min1 == NULL || min2 == NULL)
            break;
        min1->parent = nodes[i], min2->parent = nodes[i];
        nodes[i]->parent = NULL;
        nodes[i]->lchild = min1, nodes[i]->rchild = min2;
        nodes[i]->weight = min1->weight + min2->weight;
    }
    fp = fopen("hfmtree.txt", "w");
    if (fp) {
        writeTreeToFile(nodes[2 * n - 2], fp);
        fclose(fp);
    }
    if (hfm_code) {
        free(hfm_code);
        hfm_code = NULL;
    }
    hfm_code = hfm_encoding(n); //字符集编码;
    return nodes[2 * n - 2]; //返回哈夫曼树的根节点
}

char * text_encoding(int n, Code* code) { //C 对tobetrans文件的文本进行编码，存入codefile中
    FILE* fp = fopen("tobetrans.txt", "r");
    if (!fp) return NULL;
    if (!fgets(text, (int)sizeof(text), fp)) {
        text[0] = '\0';
    }
    size_t tlen = strlen(text);
    while (tlen && (text[tlen - 1] == '\n' || text[tlen - 1] == '\r')) {
        text[--tlen] = '\0';
    }
    printf("从tobetrans文件读取:%s\n", text);
    fclose(fp);
    char *textcode = (char*)malloc(sizeof(char) * 10000);
    textcode[0] = 0;

    // 编码时再次检查是否存在字符集外的字符
    bool missingChar = false;
    for (int i = 0; i < (int)strlen(text); i++) {
        bool found = false;
        for (int j = 0; j < n; j++) {
            if (text[i] == code[j].data) {
                strcat(textcode, code[j].subcode);
                found = true;
                break;
            }
        }
        if (!found) {
            if (!missingChar) {
                printf("警告：文本中有字符不在哈夫曼编码表中，已跳过这些字符。\n");
                missingChar = true;
            }
        }
    }

    printf("编码后的码:%s\n", textcode);
    fp = fopen("codefile.txt", "w");
    if (fp) {
        fprintf(fp, "%s", textcode);
        fclose(fp);
    }
    return textcode;
}

char * decoding(P_Node T) {
    char code[10000] = {0};
    FILE* fp = fopen("codefile.txt", "r");
    if (!fp) return NULL;
    if (!fgets(code, (int)sizeof(code), fp)) code[0] = '\0';
    {
        size_t clen = strlen(code);
        while (clen && (code[clen - 1] == '\n' || code[clen - 1] == '\r')) code[--clen] = '\0';
    }
    printf("成功从codefile读取密码\n");
    fclose(fp);//从codefile文件中读取待解码的密码

    char *decodedText = (char*)malloc(sizeof(char) * 10000); //用于存储解码后的文本
    decodedText[0] = 0;
    int txtLength = 0;
    P_Node cur = T;
    for (int i = 0; i < (int)strlen(code); i++) {
        if (code[i] != '0' && code[i] != '1') continue;
        if (code[i] == '0') {
            cur = cur->lchild;
        } else {
            cur = cur->rchild;
        }
        if (!cur) {
            printf("译码错误：非法码串。\n");
            decodedText[txtLength] = 0;
            return decodedText;
        }
        if (cur->lchild == NULL && cur->rchild == NULL) {
            decodedText[txtLength++] = cur->data;
            cur = T;
        }
    }
    decodedText[txtLength] = 0;
    printf("解码后文本:%s\n", decodedText);
    fp = fopen("textfile.txt", "w");
    if (fp) {
        fprintf(fp, "%s", decodedText);
        fclose(fp);
    }
    return decodedText;
}

void buildTreefromFile() { //当内存无树时从文件获取信息建立哈夫曼树及字符集信息
    FILE *fp = fopen("hfmtree.txt", "r");
    if (fp) {
        T = readTreeFromFile(fp);
        fclose(fp);
    } else {
        T = NULL;
    }
    if (hfm_code) {
        free(hfm_code);
        hfm_code = NULL;
    }
    hfm_code = (Code*)malloc(sizeof(Code) * 10000);
    n = 0;
    fp = fopen("hfm_code.txt", "r");
    if (fp) {
        while (fscanf(fp, " %c %999s", &hfm_code[n].data, hfm_code[n].subcode) == 2) {
            printf("%c %s\n", hfm_code[n].data, hfm_code[n].subcode);
            n++;
            if (n >= 9999) break;
        }
        fclose(fp);
    }
}

void printCode() { //P打印代码文件,输出codefile文件,并且写入codeprint文件
    FILE *fp = fopen("codefile.txt", "r");
    if (!fp) return;
    char out[10000] = {0};
    if (!fgets(out, (int)sizeof(out), fp)) out[0] = '\0';
    fclose(fp);
    {
        size_t olen = strlen(out);
        while (olen && (out[olen - 1] == '\n' || out[olen - 1] == '\r')) out[--olen] = '\0';
    }
    for (size_t i = 0; i < strlen(out); i += 50) {
        size_t linelen = strlen(out) - i < 50 ? strlen(out) - i : 50;
        char chunk[52] = {0};
        memcpy(chunk, out + i, linelen);
        printf("%s\n", chunk);
    }
    fp = fopen("codeprint.txt", "w");
    if (fp) {
        for (size_t i = 0; i < strlen(out); i += 50) {
            size_t linelen = strlen(out) - i < 50 ? strlen(out) - i : 50;
            size_t k;
            for (k = 0; k < linelen; k++) fputc(out[i + k], fp);
            fputc('\n', fp);
        }
        fclose(fp);
    }
}

int width, height;
//求深度
int DeepTree(P_Node T) {
    if (!T) {
        return 0;
    }
    return DeepTree(T->lchild) > DeepTree(T->rchild) ? DeepTree(T->lchild) + 1 : DeepTree(T->rchild) + 1;
}
void fillArray(P_Node &T, char *a, int i, int j) {
    int ti, tj;
    if (T) {
        *(a + (i * width) + j) = T->data;
        if (T->lchild) {
            for (ti = i + 1, tj = j - 1; tj > j - (height - i + 1) / 2; tj--) {
                *(a + ((ti)*width) + tj) = -1;
                ti++;
            }
        }
        if (T->rchild) {
            for (ti = i + 1, tj = j + 1; tj < j + (height - i + 1) / 2; tj++) {
                *(a + ((ti)*width) + tj) = 1;
                ti++;
            }
        }
        fillArray(T->lchild, a, ti, j - (height - i + 1) / 2);
        fillArray(T->rchild, a, ti, j + (height - i + 1) / 2);
    }
}

void printBiTree(P_Node &T) {
    int i, j;
    if (!T) {
        printf("哈夫曼树为空。\n");
        return;
    }
    int n = DeepTree(T);
    width = (2 << n) - 3;
    height = (2 << (n - 1)) - 1;
    char *a = (char *)malloc(sizeof(char) * (width * height));
    for (i = 0; i < height; i++) {
        for (j = 0; j < width; j++) {
            *(a + (i * width) + j) = 0;
        }
    }
    fillArray(T, a, 0, (width - 1) / 2);
    FILE* fp = fopen("treeprint.txt", "w");
    for (i = 0; i < height; i++) {
        for (j = 0; j < width; j++) {
            int cell = *(a + (i * width) + j);
            if (cell == -1) {
                printf("/");
                if (fp) fprintf(fp, "/");
            } else if (cell == 1) {
                printf("\\");
                if (fp) fprintf(fp, "\\");
            } else if (cell == 0) {
                printf(" ");
                if (fp) fprintf(fp, " ");
            } else {
                printf("%c", cell);
                if (fp) fprintf(fp, "%c", cell);
            }
        }
        printf("\n");
        if (fp) fprintf(fp, "\n");
    }
    if (fp) fclose(fp);
    free(a);
}

int main() {
    char choice;
    do {
        if (T == NULL) {
            buildTreefromFile();
        }
        printf("----------哈夫曼编译码系统----------\n");
        printf("|           I：初始化              |\n");
        printf("|           C：编码                |\n");
        printf("|           D：译码                |\n");
        printf("|           P：打印代码文件        |\n");
        printf("|           T：打印哈夫曼树        |\n");
        printf("|           E：结束运行            |\n");
        printf("------------------------------------\n");
        printf("请输入功能编号：");
        cin >> choice;
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        if (choice == 'E') {
            cout << "程序结束！" << endl;
            break;
        } else if (choice == 'I') {
            cout << "请输入字符集大小：";
            while (!(cin >> n) || n <= 0) {
                cout << "输入无效，请输入一个正整数：";
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
            }
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            T = CreatTree(n);
        } else if (choice == 'C') {
            text_encoding(n, hfm_code);
            cout << "编码成功！" << endl;
        } else if (choice == 'D') {
            decoding(T);
            cout << "译码成功！" << endl;
        } else if (choice == 'P') {
            printCode();
            cout << "打印代码文件成功！" << endl;
        } else if (choice == 'T') {
            printBiTree(T);
            cout << "打印哈夫曼树成功！" << endl;
        } else {
            cout << "无效的输入！" << endl;
        }
    } while (1);
    return 0;
}
/*
4
aabbccdd
a 2
b 2
c 2
d 2
*/
