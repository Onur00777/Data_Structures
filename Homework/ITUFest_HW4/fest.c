#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct Stage {
    char name[16];
    int height;
    struct Stage *left, *right, *next; 
} Stage;

static int height(Stage *p) { return p ? p->height : 0; }
static void update(Stage *p) {
    int a = height(p->left), b = height(p->right);
    p->height = 1 + (a > b ? a : b);
}
Stage *rotate_right(Stage *p) {
    Stage *q = p->left;
    p->left = q->right;
    q->right = p;
    update(p);
    update(q);
    return q;
}
Stage *rotate_left(Stage *p) {
    Stage *q = p->right;
    p->right = q->left;
    q->left = p;
    update(p);
    update(q);
    return q;
}
Stage *insert(Stage *p, Stage *item) {
    if (!p) {
        item->height = 1;
        return item;
    }
    if (strcmp(item->name, p->name) < 0)
        p->left = insert(p->left, item);
    else
        p->right = insert(p->right, item);
    update(p);
        int fark = height(p->left) - height(p->right);

    if (fark > 1) {                                       // SOL uzun
        if (height(p->left->left) < height(p->left->right))
            p->left = rotate_left(p->left);               // kırıksa önce düzelt
        return rotate_right(p);                           // sağa döndür
    }
    if (fark < -1) {                                      // SAĞ uzun
        if (height(p->right->right) < height(p->right->left))
            p->right = rotate_right(p->right);            // kırıksa önce düzelt
        return rotate_left(p);                            // sola döndür
    }
    return p;
}


enum { BUCKETS = 7, LIMIT = 64, TERMS = 15 };
typedef struct Expr {
    char token[8];
    struct Expr *left, *right;
} Expr;
typedef struct {
    int time, order;
    Stage *stage;
    Expr *root;
    char band[64];
} Show;

Stage *table[BUCKETS];
Show heap[LIMIT];
int count;

unsigned bucket(const char *name) {
    unsigned sum = 0;
    while (*name) sum += (unsigned char)*name++;
    return sum % BUCKETS;
}
void store(Stage *r) {
    /*unsigned bucket(const char *name) {
    unsigned sum = 0;
    while (*name) sum += (unsigned char)*name++;
    return sum % BUCKETS;
}*/
    unsigned linenumber = bucket(r->name);
    r->next = table[linenumber]; //başa gelecek olanın nexti eski baş
    table[linenumber] = r;  //yeni baş yeni gelen
}
Stage *lookup(const char *name) {
    unsigned linenumber = bucket(name);
    Stage* p = table[linenumber];
    while(p!=NULL){
        if(strcmp(p->name, name) == 0){
            return p;
        }
        p=p->next;
    }
    return NULL;
}
Expr *build_expr(Expr pool[], int n) {
    Expr* stack[TERMS]; //15 adres
    int top = 0;
    for(int i = 0; i<n; i++){
        char c = pool[i].token[0];
        if (c >= '0' && c <= '9') {      // SAYIYSA
            stack[top] = &pool[i];       
            top++;
        } else {                         // İŞARETSE
            top--;
            pool[i].right = stack[top];  //   sonuncuyu al, sağına tak
            top--;
            pool[i].left = stack[top];   //   öncekini al, soluna tak
            stack[top] = &pool[i];       //   işareti masaya koy
            //artık sadece işaret var altında da sayıları sallanıyor.
            top++;
        }
    }
    return stack[0];
}
void emit_expr(Expr *p) {
    if(p->left == NULL){
        printf("%s", p->token);
        return;
    }
    printf("(");
    emit_expr(p->left);             // solu yaz
    printf(" %s ", p->token);       // işareti yaz
    emit_expr(p->right);            // sağı yaz
    printf(")");
    (void)p;
}
int earlier(Show a, Show b) {
    return a.time < b.time || (a.time == b.time && a.order < b.order);
}
void push(Show h) {
    int i = count;
    heap[i] = h;
    count++;

    while(i>0){
        int parent = (i-1)/2;
        if(earlier(heap[i], heap[parent]) == 0) break;
        Show temp = heap[i];
        heap[i] = heap[parent];
        heap[parent] = temp;
        i = parent;
    }
}
Show pop_min(void) {
    Show min = heap[0];
    count--;
    heap[0] = heap[count]; //son kişiyi tepeye aldık ama sıra yanlış. düzeltilecek.
    
    
    //2*i + 1 işlemi numarası i olanın çocuğunun numarasını verir. 
    int i = 0;
    while (2 * i + 1 < count) {  // sol çocuğun numarasında biri gerçekten var mı?
        int child = 2 * i + 1;   // şimdilik sol çocuğu seç


        // sağ çocuk da varsa VE soldan erkense, onu seç
        if (child + 1 < count && earlier(heap[child + 1], heap[child]))
            child = child + 1;

        // seçtiğim çocuk benden erken değilse yerim doğru, dur
        if (earlier(heap[child], heap[i]) == 0) break;

        Show temp = heap[i];     // çocukla yer değiştir (push'takinin aynısı)
        heap[i] = heap[child];
        heap[child] = temp;

        i = child;               // artık çocuğun yerindeyim, bir kat aşağıda
    }
    return min;   
}
void emit_show(Show h) {
    printf("  if (end_%s <= %d) {\n", h.stage->name, h.time);
    printf("    end_%s = %d + ", h.stage->name, h.time);
    emit_expr(h.root);
    printf(";\n");
    printf("    puts(\"BOOK %s\");\n", h.band);
    printf("  } else puts(\"CLASH %s\");\n", h.band);
}


void emit_results(Stage *p) {
    if (p == NULL) return;
    emit_results(p->left);
    printf("  printf(\"%s %%d\\n\", end_%s);\n", p->name, p->name);
    emit_results(p->right);
}

int main(void) {
    Stage stages[LIMIT] = {0}, *root = NULL;
    Expr pool[LIMIT][TERMS] = {0};
    int size = 0, order = 0;
    char line[256];
    const char *sep = " \t\r\n";
    while (fgets(line, sizeof line, stdin)) {
        char *kind = strtok(line, sep);
        if (!kind) continue;
        if (!strcmp(kind, "STAGE")) {
            Stage *r = &stages[size++];
            strcpy(r->name, strtok(NULL, sep));
            store(r);
            root = insert(root, r);
        } else {
            int time = atoi(strtok(NULL, sep));
            char *name = strtok(NULL, sep);
            Stage *r = lookup(name);
            if (!r) {
                fprintf(stderr, "Unknown stage: %s\n", name);
                return 1;
            }
            char *band = strtok(NULL, sep);
            int n = 0;
            char *t;
            while ((t = strtok(NULL, sep)))
                strcpy(pool[order][n++].token, t);
            Expr *expr = build_expr(pool[order], n);
            Show show = {time, order, r, expr, {0}};
            strcpy(show.band, band);
            // Artist names use underscores for spaces in FestScript.
            for (char *c = show.band; *c; ++c)
                if (*c == '_') *c = ' ';
            push(show);
            order++;
        }
    }
    puts("#include <stdio.h>\nint main(void) {");
    for (int i = 0; i < size; i++)
        printf("  int end_%s = 0;\n", stages[i].name);
    while (count > 0) {
        emit_show(pop_min());
    }
    puts("  puts(\"CLOSING\");");
    emit_results(root);
    puts("  return 0;\n}");
    return 0;
}
