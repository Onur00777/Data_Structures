#include <assert.h>
#define main translator_main
#include SOURCE
#undef main
int main(void) {
    puts("Stage 1");
    Stage a = {.name="a"}, h = {.name="h"};
    store(&a); store(&h);
    assert(lookup("a")==&a && lookup("h")==&h && !lookup("o"));
    puts("Stage 2");
    Expr pool[] = {{.token="8"},{.token="3"},{.token="-"}};
    Expr *p = build_expr(pool,3);
    assert(p==pool+2 && p->left==pool && p->right==pool+1);
    puts("Stage 3");
    int times[] = {5,2,2,4}, expected[] = {1,2,3,0};
    for(int i=0;i<4;i++) push((Show){.time=times[i],.order=i});
    for(int i=0;i<4;i++) assert(pop_min().order==expected[i]);
    assert(count==0);
    // The earlier child can be on either side when both start at minute 10.
    for (int left_order = 0; left_order <= 1; ++left_order) {
        heap[0] = (Show){.time=5, .order=2};
        heap[1] = (Show){.time=10, .order=left_order};
        heap[2] = (Show){.time=10, .order=1-left_order};
        heap[3] = (Show){.time=20, .order=3};
        count = 4;
        int equal_time_order[] = {2, 0, 1, 3};
        for (int i = 0; i < 4; ++i)
            assert(pop_min().order == equal_time_order[i]);
        assert(count == 0);
    }
    puts("Stage 4");
    const char *cases[] = {"abc","cba","acb","cab"};
    for(int i=0;i<4;i++){
        Stage nodes[3]={0}, *root=NULL;
        for(int j=0;j<3;j++){
            nodes[j].name[0]=cases[i][j];
            root=insert(root,&nodes[j]);
        }
        assert(root && root->name[0]=='b' && height(root)==2);
        assert(height(root->left)==1 && height(root->right)==1);
    }
    puts("Unit tests passed");
}
