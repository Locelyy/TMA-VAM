#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <string.h>

#define TRUE 1
#define FALSE 0
#define MAX 100

// ----------------- Global problem data (as in original) -----------------
int N_ROWS, N_COLS;
int costs[MAX][MAX];
int supply[MAX], demand[MAX];

// ----------------- Utility (biaya, BFS, print) -----------------
static long long total_cost_ll(int m, int n, int cost[MAX][MAX], int alloc[MAX][MAX])
{
    long long tot = 0;
    for (int i = 0; i < m; i++)
        for (int j = 0; j < n; j++)
            tot += (long long)cost[i][j] * (long long)alloc[i][j];
    return tot;
}

static int count_positive(int m, int n, int alloc[MAX][MAX])
{
    int c = 0;
    for (int i = 0; i < m; i++)
        for (int j = 0; j < n; j++)
            if (alloc[i][j] > 0) c++;
    return c;
}

static void zero_matrix(int m, int n, int a[MAX][MAX])
{
    for (int i = 0; i < m; i++)
        for (int j = 0; j < n; j++)
            a[i][j] = 0;
}

static void print_alloc(const char *title, int m, int n, int alloc[MAX][MAX])
{
    printf("\n%s\n", title);
    for (int i = 0; i < m; i++) {
        for (int j = 0; j < n; j++) {
            printf("%d\t", alloc[i][j]);
        }
        printf("\n");
    }
}

// ----------------- DSU (untuk membangun basis tree) -----------------
typedef struct {
    int p[2*MAX + 5];
    int r[2*MAX + 5];
    int n;
} DSU;

static void dsu_init(DSU *d, int n)
{
    d->n = n;
    for (int i = 0; i < n; i++) { d->p[i] = i; d->r[i] = 0; }
}

static int dsu_find(DSU *d, int x)
{
    if (d->p[x] != x) d->p[x] = dsu_find(d, d->p[x]);
    return d->p[x];
}

static void dsu_union(DSU *d, int a, int b)
{
    a = dsu_find(d, a);
    b = dsu_find(d, b);
    if (a == b) return;
    if (d->r[a] < d->r[b]) d->p[a] = b;
    else if (d->r[a] > d->r[b]) d->p[b] = a;
    else { d->p[b] = a; d->r[a]++; }
}

// ----------------- Basis reduction (kalau alloc positif > m+n-1) -----------------
// Mengurangi jumlah sel alokasi positif sampai <= m+n-1, tanpa merusak feasibility.
// Ini hanya "preprocess" supaya MODI bisa jalan pada basis tree.
static int reduce_to_bfs_if_needed(int m, int n, int cost[MAX][MAX], int alloc[MAX][MAX])
{
    const int need = m + n - 1;
    int steps = 0;

    while (count_positive(m, n, alloc) > need)
    {
        int basic[MAX][MAX];
        for (int i = 0; i < m; i++)
            for (int j = 0; j < n; j++)
                basic[i][j] = 0;

        DSU d;
        dsu_init(&d, m + n);

        // build spanning forest from positive allocations
        for (int i = 0; i < m; i++) {
            for (int j = 0; j < n; j++) {
                if (alloc[i][j] <= 0) continue;
                if (dsu_find(&d, i) != dsu_find(&d, m + j)) {
                    basic[i][j] = 1;
                    dsu_union(&d, i, m + j);
                }
            }
        }

        // find an extra positive edge that would create a cycle
        int extraI = -1, extraJ = -1;
        for (int i = 0; i < m && extraI == -1; i++) {
            for (int j = 0; j < n; j++) {
                if (alloc[i][j] <= 0) continue;
                if (basic[i][j]) continue;
                if (dsu_find(&d, i) == dsu_find(&d, m + j)) {
                    extraI = i; extraJ = j;
                    break;
                }
            }
        }
        if (extraI == -1) break;

        // build adjacency from forest (tree edges)
        const int nodeN = m + n;
        int head[2*MAX + 5];
        int to[2*(2*MAX + 5)];
        int nxt[2*(2*MAX + 5)];
        int ei[2*(2*MAX + 5)];
        int ej[2*(2*MAX + 5)];
        for (int k = 0; k < nodeN; k++) head[k] = -1;
        int ec = 0;

        for (int i = 0; i < m; i++) {
            for (int j = 0; j < n; j++) {
                if (!basic[i][j]) continue;
                int a = i;
                int b = m + j;
                to[ec] = b; ei[ec] = i; ej[ec] = j; nxt[ec] = head[a]; head[a] = ec; ec++;
                to[ec] = a; ei[ec] = i; ej[ec] = j; nxt[ec] = head[b]; head[b] = ec; ec++;
            }
        }

        // BFS path from row(extraI) to col(extraJ) in the tree
        int start = extraI;
        int target = m + extraJ;
        int q[2*MAX + 5];
        char vis[2*MAX + 5];
        int parNode[2*MAX + 5];
        int parEdge[2*MAX + 5];
        for (int k = 0; k < nodeN; k++) { vis[k] = 0; parNode[k] = -1; parEdge[k] = -1; }

        int qs = 0, qe = 0;
        q[qe++] = start; vis[start] = 1;
        while (qs < qe && !vis[target]) {
            int cur = q[qs++];
            for (int e = head[cur]; e != -1; e = nxt[e]) {
                int nb = to[e];
                if (!vis[nb]) {
                    vis[nb] = 1;
                    parNode[nb] = cur;
                    parEdge[nb] = e;
                    q[qe++] = nb;
                    if (nb == target) break;
                }
            }
        }
        if (!vis[target]) break;

        // reconstruct path edges
        int pathI[2*MAX + 5];
        int pathJ[2*MAX + 5];
        int pathLen = 0;
        int node = target;
        while (node != start) {
            int e = parEdge[node];
            pathI[pathLen] = ei[e];
            pathJ[pathLen] = ej[e];
            pathLen++;
            node = parNode[node];
        }

        // cycle edges: k=0 extra edge, k=1..pathLen path edges
        // start with '-' at extra edge so we can remove one positive allocation
        int theta = INT_MAX;

        // minus edges: k even (0,2,4,...) where k=0 is extra edge
        for (int k = 0; k <= pathLen; k += 2) {
            int ci, cj;
            if (k == 0) { ci = extraI; cj = extraJ; }
            else { ci = pathI[k - 1]; cj = pathJ[k - 1]; }

            int val = alloc[ci][cj];
            if (val < theta) theta = val;
        }
        if (theta <= 0 || theta == INT_MAX) break;

        // apply update
        alloc[extraI][extraJ] -= theta;
        for (int k = 1; k <= pathLen; k++) {
            int ci = pathI[k - 1];
            int cj = pathJ[k - 1];
            if (k % 2 == 1) alloc[ci][cj] += theta;
            else            alloc[ci][cj] -= theta;
        }

        // sanitize
        for (int i = 0; i < m; i++)
            for (int j = 0; j < n; j++)
                if (alloc[i][j] < 0) alloc[i][j] = 0;

        steps++;
        if (steps > 200000) break; // safety
    }

    return steps;
}

// ----------------- Build basis tree from alloc (alloc>0 wajib basic, tambah 0 sampai m+n-1) -----------------
static int build_basis_tree_from_alloc(int m, int n, int cost[MAX][MAX], int alloc[MAX][MAX], int basic[MAX][MAX])
{
    const int need = m + n - 1;

    for (int i = 0; i < m; i++)
        for (int j = 0; j < n; j++)
            basic[i][j] = 0;

    DSU d;
    dsu_init(&d, m + n);

    int basic_count = 0;

    // all positive allocations are basic
    for (int i = 0; i < m; i++) {
        for (int j = 0; j < n; j++) {
            if (alloc[i][j] > 0) {
                basic[i][j] = 1;
                basic_count++;
                dsu_union(&d, i, m + j);
            }
        }
    }

    // add zero cells to connect components and reach need, avoid cycles
    while (basic_count < need) {
        int bi = -1, bj = -1;
        int best_cost = INT_MAX;

        for (int i = 0; i < m; i++) {
            for (int j = 0; j < n; j++) {
                if (basic[i][j]) continue;
                if (alloc[i][j] != 0) continue;
                if (dsu_find(&d, i) == dsu_find(&d, m + j)) continue; // avoid cycle

                if (cost[i][j] < best_cost || (cost[i][j] == best_cost && (bi == -1 || i < bi || (i == bi && j < bj)))) {
                    best_cost = cost[i][j];
                    bi = i; bj = j;
                }
            }
        }

        if (bi == -1) {
            // fallback: any 0 cell
            for (int i = 0; i < m && bi == -1; i++)
                for (int j = 0; j < n && bi == -1; j++)
                    if (!basic[i][j] && alloc[i][j] == 0) { bi = i; bj = j; }
        }
        if (bi == -1) break;

        basic[bi][bj] = 1;
        basic_count++;
        dsu_union(&d, bi, m + bj);
    }

    return basic_count;
}

// ----------------- Stepping Stone / MODI Optimization (robust, count pivots) -----------------
static int stepping_stone_optimize(int m, int n, int cost[MAX][MAX], int alloc[MAX][MAX], int basic[MAX][MAX],
                                  int max_iter, int *pivot_improve, int *pivot_degenerate)
{
    if (pivot_improve) *pivot_improve = 0;
    if (pivot_degenerate) *pivot_degenerate = 0;

    const int nodeN = m + n;
    const int need  = m + n - 1;

    int *head    = (int*)malloc(nodeN * sizeof(int));
    int *to      = (int*)malloc((2 * (need + 5)) * sizeof(int));
    int *nxt     = (int*)malloc((2 * (need + 5)) * sizeof(int));
    int *ei      = (int*)malloc((2 * (need + 5)) * sizeof(int));
    int *ej      = (int*)malloc((2 * (need + 5)) * sizeof(int));
    int *q       = (int*)malloc(nodeN * sizeof(int));
    int *parNode = (int*)malloc(nodeN * sizeof(int));
    int *parEdge = (int*)malloc(nodeN * sizeof(int));
    char *vis    = (char*)malloc(nodeN * sizeof(char));
    int *u       = (int*)malloc(m * sizeof(int));
    int *v       = (int*)malloc(n * sizeof(int));
    char *uKnown = (char*)malloc(m * sizeof(char));
    char *vKnown = (char*)malloc(n * sizeof(char));
    int *pathI   = (int*)malloc((need + 5) * sizeof(int));
    int *pathJ   = (int*)malloc((need + 5) * sizeof(int));

    if (!head || !to || !nxt || !ei || !ej || !q || !parNode || !parEdge || !vis ||
        !u || !v || !uKnown || !vKnown || !pathI || !pathJ)
    {
        fprintf(stderr, "[ERROR] Alokasi memori gagal.\n");
        free(head); free(to); free(nxt); free(ei); free(ej);
        free(q); free(parNode); free(parEdge); free(vis);
        free(u); free(v); free(uKnown); free(vKnown);
        free(pathI); free(pathJ);
        return 0;
    }

    int pivots = 0;

    for (int iter = 0; iter < max_iter; iter++)
    {
        // ----- build adjacency from current basis (tree) -----
        for (int k = 0; k < nodeN; k++) head[k] = -1;
        int ec = 0;
        for (int i = 0; i < m; i++) {
            for (int j = 0; j < n; j++) {
                if (!basic[i][j]) continue;
                int a = i;
                int b = m + j;
                to[ec] = b; ei[ec] = i; ej[ec] = j; nxt[ec] = head[a]; head[a] = ec; ec++;
                to[ec] = a; ei[ec] = i; ej[ec] = j; nxt[ec] = head[b]; head[b] = ec; ec++;
            }
        }

        // ----- compute potentials u,v via BFS on each component -----
        for (int i = 0; i < m; i++) { uKnown[i] = 0; u[i] = 0; }
        for (int j = 0; j < n; j++) { vKnown[j] = 0; v[j] = 0; }

        for (int seed = 0; seed < m; seed++)
        {
            if (uKnown[seed]) continue;
            uKnown[seed] = 1;
            u[seed] = 0;

            int qs = 0, qe = 0;
            q[qe++] = seed;

            while (qs < qe)
            {
                int cur = q[qs++];
                if (cur < m)
                {
                    int ri = cur;
                    for (int e = head[cur]; e != -1; e = nxt[e])
                    {
                        int nb = to[e];
                        int cj = nb - m;
                        if (cj < 0 || cj >= n) continue;
                        if (!vKnown[cj])
                        {
                            vKnown[cj] = 1;
                            v[cj] = cost[ri][cj] - u[ri];
                            q[qe++] = nb;
                        }
                    }
                }
                else
                {
                    int cj = cur - m;
                    for (int e = head[cur]; e != -1; e = nxt[e])
                    {
                        int nb = to[e];
                        int ri = nb;
                        if (ri < 0 || ri >= m) continue;
                        if (!uKnown[ri])
                        {
                            uKnown[ri] = 1;
                            u[ri] = cost[ri][cj] - v[cj];
                            q[qe++] = nb;
                        }
                    }
                }
            }
        }

        // ----- choose entering cell (most negative reduced cost) -----
        int bestDelta = 0;
        int enterI = -1, enterJ = -1;
        for (int i = 0; i < m; i++)
        {
            for (int j = 0; j < n; j++)
            {
                if (basic[i][j]) continue;
                if (!uKnown[i] || !vKnown[j]) continue;
                int delta = cost[i][j] - (u[i] + v[j]);
                if (delta < bestDelta)
                {
                    bestDelta = delta;
                    enterI = i; enterJ = j;
                }
                else if (delta == bestDelta && delta < 0)
                {
                    // Bland tie-break
                    if (enterI == -1 || i < enterI || (i == enterI && j < enterJ))
                    {
                        enterI = i; enterJ = j;
                    }
                }
            }
        }

        if (enterI == -1)
        {
            // already optimal
            break;
        }

        // ----- find unique path in basis tree: row enterI -> col enterJ -----
        int startNode  = enterI;
        int targetNode = m + enterJ;
        for (int k = 0; k < nodeN; k++) { vis[k] = 0; parNode[k] = -1; parEdge[k] = -1; }
        int qs = 0, qe = 0;
        q[qe++] = startNode; vis[startNode] = 1;
        while (qs < qe && !vis[targetNode])
        {
            int cur = q[qs++];
            for (int e = head[cur]; e != -1; e = nxt[e])
            {
                int nb = to[e];
                if (!vis[nb])
                {
                    vis[nb] = 1;
                    parNode[nb] = cur;
                    parEdge[nb] = e;
                    q[qe++] = nb;
                    if (nb == targetNode) break;
                }
            }
        }
        if (!vis[targetNode])
        {
            fprintf(stderr, "[ERROR] Basis tidak terhubung (path tidak ditemukan).\n");
            break;
        }

        // reconstruct path edges from target -> start
        int pathLen = 0;
        int node = targetNode;
        while (node != startNode)
        {
            int e = parEdge[node];
            pathI[pathLen] = ei[e];
            pathJ[pathLen] = ej[e];
            pathLen++;
            node = parNode[node];
        }

        // ----- compute theta on minus positions (k=1,3,5,...) -----
        int theta = INT_MAX;
        int leaveI = -1, leaveJ = -1;
        for (int k = 1; k <= pathLen; k += 2)
        {
            int ci = pathI[k - 1];
            int cj = pathJ[k - 1];
            int val = alloc[ci][cj]; // boleh 0 (degenerate)
            if (val < theta || (val == theta && (leaveI == -1 || ci < leaveI || (ci == leaveI && cj < leaveJ))))
            {
                theta = val;
                leaveI = ci; leaveJ = cj;
            }
        }
        if (theta == INT_MAX)
        {
            fprintf(stderr, "[ERROR] Theta tidak ditemukan.\n");
            break;
        }

        // ----- apply update (theta boleh 0) -----
        alloc[enterI][enterJ] += theta;
        for (int k = 1; k <= pathLen; k++)
        {
            int ci = pathI[k - 1];
            int cj = pathJ[k - 1];
            if (k % 2 == 1) alloc[ci][cj] -= theta; // minus
            else            alloc[ci][cj] += theta; // plus
        }

        // update basis
        basic[enterI][enterJ] = 1;
        basic[leaveI][leaveJ] = 0;

        pivots++;
        if (theta > 0) { if (pivot_improve) (*pivot_improve)++; }
        else           { if (pivot_degenerate) (*pivot_degenerate)++; }

        if (pivots > 200000) break; // safety
    }

    free(head); free(to); free(nxt); free(ei); free(ej);
    free(q); free(parNode); free(parEdge); free(vis);
    free(u); free(v); free(uKnown); free(vKnown);
    free(pathI); free(pathJ);

    return pivots;
}

int main(int argc,char**argv){
    FILE*f=fopen(argv[1],"r"); FILE*g=fopen(argv[2],"r");
    if(!f||!g){fprintf(stderr,"open fail\n");return 1;}
    int m,n; fscanf(f,"%d %d",&m,&n);
    for(int i=0;i<m;i++)for(int j=0;j<n;j++)fscanf(f,"%d",&costs[i][j]);
    int ts=0,td=0;
    for(int i=0;i<m;i++){fscanf(f,"%d",&supply[i]);ts+=supply[i];}
    for(int j=0;j<n;j++){fscanf(g?f:f,"%d",&demand[j]);td+=demand[j];}
    int am,an; fscanf(g,"%d %d",&am,&an);
    int alloc[MAX][MAX]; long long chk=0; int feas=1;
    int rs[MAX]={0},cs[MAX]={0};
    for(int i=0;i<m;i++)for(int j=0;j<n;j++){fscanf(g,"%d",&alloc[i][j]); rs[i]+=alloc[i][j]; cs[j]+=alloc[i][j]; if(alloc[i][j]<0)feas=0;}
    for(int i=0;i<m;i++) if(rs[i]!=supply[i]) feas=0;
    for(int j=0;j<n;j++) if(cs[j]!=demand[j]) feas=0;
    long long cib=total_cost_ll(m,n,costs,alloc);
    int need=m+n-1,pre=0;
    if(!feas){printf("INFEASIBLE %lld\n",cib);return 0;}
    if(count_positive(m,n,alloc)>need) pre=reduce_to_bfs_if_needed(m,n,costs,alloc);
    int basic[MAX][MAX]; build_basis_tree_from_alloc(m,n,costs,alloc,basic);
    int pi=0,pd=0; int piv=stepping_stone_optimize(m,n,costs,alloc,basic,200000,&pi,&pd);
    long long copt=total_cost_ll(m,n,costs,alloc);
    printf("OK %d %d %d %lld %lld %d\n",piv,pi,pd,cib,copt,pre);
    return 0;
}
