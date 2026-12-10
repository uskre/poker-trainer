// Heads-up postflop subgame solver (vector-form Discounted CFR).
// Player 0 = OOP (acts first each street), player 1 = IP.
// Payoffs are chips won relative to folding now: winner gets pot P plus the loser's added chips.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <dispatch/dispatch.h>

#define MAXH 1326
#define MAXA 8
#define S20 (1 << 20)

static int straightHigh(int mask) {
  int m = (mask << 1) | ((mask >> 12) & 1);
  for (int h = 9; h >= 0; h--) if (((m >> h) & 31) == 31) return h + 3;
  return -1;
}
static int topRanks(int mask, int n, int *out) {
  int k = 0;
  for (int r = 12; r >= 0 && k < n; r--) if (mask & (1 << r)) out[k++] = r;
  return k;
}
static int pack(int *a, int n) { int v = 0; for (int i = 0; i < 5; i++) v = v * 16 + (i < n ? a[i] : 0); return v; }
// same ordering as eval7 in index.html
static int eval7(const int *cs, int n) {
  int rc[13] = {0}, sc[4] = {0}, sm[4] = {0}, rm = 0;
  for (int i = 0; i < n; i++) { int r = cs[i] >> 2, s = cs[i] & 3; rc[r]++; sc[s]++; sm[s] |= 1 << r; rm |= 1 << r; }
  int f = -1; for (int s = 0; s < 4; s++) if (sc[s] >= 5) f = s;
  if (f >= 0) { int h = straightHigh(sm[f]); if (h >= 0) return 8 * S20 + h; }
  int q = -1, trips[3], nt = 0, pairs[4], np = 0, a[5], t[5];
  for (int r = 12; r >= 0; r--) { if (rc[r] == 4) q = r; else if (rc[r] == 3) trips[nt++] = r; else if (rc[r] == 2) pairs[np++] = r; }
  if (q >= 0) { a[0] = q; topRanks(rm & ~(1 << q), 1, a + 1); return 7 * S20 + pack(a, 2); }
  if (nt && (nt > 1 || np)) { a[0] = trips[0]; int x = nt > 1 ? trips[1] : -1, y = np ? pairs[0] : -1; a[1] = x > y ? x : y; return 6 * S20 + pack(a, 2); }
  if (f >= 0) { topRanks(sm[f], 5, a); return 5 * S20 + pack(a, 5); }
  int h = straightHigh(rm);
  if (h >= 0) return 4 * S20 + h;
  if (nt) { a[0] = trips[0]; topRanks(rm & ~(1 << trips[0]), 2, a + 1); return 3 * S20 + pack(a, 3); }
  if (np >= 2) { a[0] = pairs[0]; a[1] = pairs[1]; topRanks(rm & ~(1 << pairs[0]) & ~(1 << pairs[1]), 1, a + 2); return 2 * S20 + pack(a, 3); }
  if (np) { a[0] = pairs[0]; topRanks(rm & ~(1 << pairs[0]), 3, a + 1); return S20 + pack(a, 4); }
  int k = topRanks(rm, 5, t); return pack(t, k);
}

// ---- input ----
static int nb0, board0[5];
static float P0, STACK;
static int nsz[3], nrz[3], allinOpt[3], maxr[3];
static float sz[3][4], rz[3][4];
static float thresh = 0.67f;
static int iters = 300;
static int nh[2], hc[2][MAXH][2];
static float hw[2][MAXH];
static int same[2][MAXH]; // index of the identical combo in the other player's list, or -1

// ---- tree ----
enum { ACT, CHANCE, FOLD, SHOW };
typedef struct Node {
  int type, player, street, nb, board[5], nact, folder;
  float add[2];
  char lab[MAXA][8];
  struct Node **ch;
  float *reg, *ssum; // [nact][nh[player]]
  int q;             // query id or -1
  struct SD *sd;
} Node;
static long nNodes = 0, nAct = 0, memFloats = 0;

typedef struct SD { int key; int *st[2]; int *ord[2]; int n[2]; struct SD *next; } SD;
#define HB 4096
static SD *sdTab[HB];
static int *cmpS;
static int cmpAsc(const void *a, const void *b) { int x = cmpS[*(int *)a], y = cmpS[*(int *)b]; return (x > y) - (x < y); }
static SD *getSD(int *bd) {
  int s[5]; memcpy(s, bd, sizeof s);
  for (int i = 0; i < 5; i++) for (int j = i + 1; j < 5; j++) if (s[j] < s[i]) { int t = s[i]; s[i] = s[j]; s[j] = t; }
  long key = 0; for (int i = 0; i < 5; i++) key = key * 52 + s[i];
  int hb = (int)(key % HB);
  for (SD *d = sdTab[hb]; d; d = d->next) if (d->key == key) return d;
  SD *d = calloc(1, sizeof(SD)); d->key = (int)key;
  for (int p = 0; p < 2; p++) {
    d->st[p] = malloc(sizeof(int) * nh[p]); d->ord[p] = malloc(sizeof(int) * nh[p]); int k = 0;
    for (int i = 0; i < nh[p]; i++) {
      int a = hc[p][i][0], b = hc[p][i][1], bad = 0;
      for (int j = 0; j < 5; j++) if (bd[j] == a || bd[j] == b) bad = 1;
      if (bad) { d->st[p][i] = -1; continue; }
      int cs[7] = {a, b, bd[0], bd[1], bd[2], bd[3], bd[4]};
      d->st[p][i] = eval7(cs, 7); d->ord[p][k++] = i;
    }
    d->n[p] = k; cmpS = d->st[p]; qsort(d->ord[p], k, sizeof(int), cmpAsc);
  }
  d->next = sdTab[hb]; sdTab[hb] = d; return d;
}

static Node *newNode(int type, int street, int nb, const int *bd, const float *add) {
  Node *n = calloc(1, sizeof(Node)); n->type = type; n->street = street; n->nb = nb; memcpy(n->board, bd, sizeof(int) * nb);
  n->add[0] = add[0]; n->add[1] = add[1]; n->q = -1; nNodes++; return n;
}
static Node *build(int street, int nb, const int *bd, float *add, float *sb, int p, int nr, int nactedStreet);
// street over: deal the next card, or showdown on the river
static Node *streetEnd(int street, int nb, const int *bd, float *add) {
  if (nb == 5) { Node *n = newNode(SHOW, street, nb, bd, add); n->sd = getSD(n->board); return n; }
  Node *n = newNode(CHANCE, street, nb, bd, add);
  n->nact = 52; n->ch = calloc(52, sizeof(Node *));
  for (int c = 0; c < 52; c++) {
    int dup = 0; for (int j = 0; j < nb; j++) if (bd[j] == c) dup = 1;
    if (dup) continue;
    int b2[5]; memcpy(b2, bd, sizeof(int) * nb); b2[nb] = c;
    float sb[2] = {0, 0};
    int allin = add[0] >= STACK - 1e-3 || add[1] >= STACK - 1e-3;
    n->ch[c] = allin ? streetEnd(street + 1, nb + 1, b2, add) : build(street + 1, nb + 1, b2, add, sb, 0, 0, 0);
  }
  return n;
}
static void addChild(Node *n, const char *lab, Node *c) { strcpy(n->lab[n->nact], lab); n->ch[n->nact++] = c; }
static Node *build(int street, int nb, const int *bd, float *add, float *sb, int p, int nr, int nacted) {
  int o = 1 - p, si = street > 2 ? 2 : street;
  Node *n = newNode(ACT, street, nb, bd, add); n->player = p; n->ch = calloc(MAXA, sizeof(Node *)); nAct++;
  float pot = P0 + add[0] + add[1], rem = STACK - add[p];
  float done[MAXA]; int nd = 0;
  #define SEEN(x) ({ int _s = 0; for (int _k = 0; _k < nd; _k++) if (fabsf(done[_k] - (x)) < 1e-3) _s = 1; _s; })
  if (sb[p] >= sb[o]) { // nothing to call
    float a2[2] = {add[0], add[1]};
    if (p == 1) addChild(n, "x", streetEnd(street, nb, bd, a2));
    else { float s2[2] = {sb[0], sb[1]}; addChild(n, "x", build(street, nb, bd, a2, s2, 1, nr, 1)); }
    for (int k = 0; k < nsz[si] + (allinOpt[si] == 2); k++) {
      float amt = k < nsz[si] ? sz[si][k] * pot : rem;
      char lab[8]; if (k < nsz[si]) snprintf(lab, 8, "b%d", (int)lroundf(sz[si][k] * 100)); else strcpy(lab, "a");
      if (amt >= thresh * rem) { amt = rem; strcpy(lab, "a"); }
      if (amt <= 0 || SEEN(amt)) continue; done[nd++] = amt;
      float a3[2] = {add[0], add[1]}, s3[2] = {sb[0], sb[1]}; a3[p] += amt; s3[p] += amt;
      addChild(n, lab, build(street, nb, bd, a3, s3, o, nr + 1, 1));
    }
  } else { // facing a bet
    float a2[2] = {add[0], add[1]};
    Node *f = newNode(FOLD, street, nb, bd, a2); f->folder = p; addChild(n, "f", f);
    float call = sb[o] - sb[p]; if (call > rem) call = rem;
    float a3[2] = {add[0], add[1]}; a3[p] += call;
    addChild(n, "c", streetEnd(street, nb, bd, a3));
    int oppAllin = add[o] >= STACK - 1e-3;
    if (nr < maxr[si] && !oppAllin && rem > call) {
      done[nd++] = call;
      for (int k = 0; k < nrz[si] + (allinOpt[si] > 0); k++) {
        float to = k < nrz[si] ? rz[si][k] * sb[o] : sb[p] + rem, amt = to - sb[p];
        char lab[8]; if (k < nrz[si]) snprintf(lab, 8, "r%d", (int)lroundf(rz[si][k] * 10)); else strcpy(lab, "a");
        if (amt >= thresh * rem) { amt = rem; strcpy(lab, "a"); }
        if (SEEN(amt)) continue; done[nd++] = amt;
        float a4[2] = {add[0], add[1]}, s4[2] = {sb[0], sb[1]}; a4[p] += amt; s4[p] += amt;
        addChild(n, lab, build(street, nb, bd, a4, s4, o, nr + 1, 1));
      }
    }
  }
  n->reg = calloc((size_t)n->nact * nh[p], sizeof(float));
  n->ssum = calloc((size_t)n->nact * nh[p], sizeof(float));
  memFloats += 2L * n->nact * nh[p];
  return n;
}

// ---- arena for per-call vectors ----
static __thread float *arena; static __thread size_t atop = 0; static size_t acap = 1 << 24;
static float *alloc(int n) { if (!arena) arena = malloc(acap * sizeof(float)); float *p = arena + atop; atop += n; if (atop > acap) { fprintf(stderr, "arena\n"); exit(1); } return p; }

// opponent mass that does not share a card with each traverser hand
static void validMass(int t, const float *orc, float *tot, const Node *nd) {
  int o = 1 - t; float C[52] = {0}, R = 0;
  for (int j = 0; j < nh[o]; j++) if (orc[j] != 0) { R += orc[j]; C[hc[o][j][0]] += orc[j]; C[hc[o][j][1]] += orc[j]; }
  for (int i = 0; i < nh[t]; i++) tot[i] = R - C[hc[t][i][0]] - C[hc[t][i][1]] + (same[t][i] >= 0 ? orc[same[t][i]] : 0);
}
static void showdown(const Node *nd, int t, const float *orc, float *out) {
  int o = 1 - t; SD *d = nd->sd; float A = nd->add[0], P = P0;
  float *tot = alloc(nh[t]), *W = alloc(nh[t]), *Lo = alloc(nh[t]);
  validMass(t, orc, tot, nd);
  float cum = 0, cc[52]; memset(cc, 0, sizeof cc);
  int *st = d->st[t], *so = d->st[o], *ot = d->ord[t], *oo = d->ord[o], j = 0;
  for (int k = 0; k < d->n[t]; k++) {
    int i = ot[k];
    while (j < d->n[o] && so[oo[j]] < st[i]) { int h = oo[j]; float r = orc[h]; cum += r; cc[hc[o][h][0]] += r; cc[hc[o][h][1]] += r; j++; }
    W[i] = cum - cc[hc[t][i][0]] - cc[hc[t][i][1]];
  }
  cum = 0; memset(cc, 0, sizeof cc); j = d->n[o] - 1;
  for (int k = d->n[t] - 1; k >= 0; k--) {
    int i = ot[k];
    while (j >= 0 && so[oo[j]] > st[i]) { int h = oo[j]; float r = orc[h]; cum += r; cc[hc[o][h][0]] += r; cc[hc[o][h][1]] += r; j--; }
    Lo[i] = cum - cc[hc[t][i][0]] - cc[hc[t][i][1]];
  }
  for (int i = 0; i < nh[t]; i++) out[i] = st[i] < 0 ? 0 : (P + A) * W[i] - A * Lo[i] + 0.5f * P * (tot[i] - W[i] - Lo[i]);
}
static void foldv(const Node *nd, int t, const float *orc, float *out) {
  float *tot = alloc(nh[t]); validMass(t, orc, tot, nd);
  int f = nd->folder; float u = f == t ? -nd->add[f] : P0 + nd->add[f];
  for (int i = 0; i < nh[t]; i++) out[i] = u * tot[i];
}
static void strat(const Node *n, float *s, int avg) {
  int h = nh[n->player], A = n->nact; const float *src = avg ? n->ssum : n->reg;
  for (int i = 0; i < h; i++) {
    float sum = 0; for (int a = 0; a < A; a++) { float v = src[a * h + i]; if (v > 0) sum += v; }
    for (int a = 0; a < A; a++) { float v = src[a * h + i]; s[a * h + i] = sum > 0 ? (v > 0 ? v / sum : 0) : 1.0f / A; }
  }
}
static int blocks(int p, int i, int c) { return hc[p][i][0] == c || hc[p][i][1] == c; }

// mode 0: CFR update; 1: evaluate average strategies; 2: best response for t
static float dPos, dNeg, dStr;
typedef struct { float *treach, *oreach, *ev[MAXA], *strat; int done; } QRec;
static QRec qr[64][2];
static void cfr(Node *n, int t, const float *tr, const float *orc, float *out, int mode) {
  size_t mark = atop;
  if (n->type == SHOW) { showdown(n, t, orc, out); atop = mark; return; }
  if (n->type == FOLD) { foldv(n, t, orc, out); atop = mark; return; }
  int ht = nh[t], ho = nh[1 - t];
  { int any = 0; for (int j = 0; j < ho; j++) if (orc[j] != 0) { any = 1; break; }
    if (!any && n->q < 0) { memset(out, 0, sizeof(float) * ht); atop = mark; return; } }
  if (n->type == CHANCE && n->street == 0) { // flop to turn: deal turn cards in parallel
    int k = 52 - n->nb - 4; float w = 1.0f / k;
    if (mode == 1 && n->q >= 0) { QRec *R = &qr[n->q][t]; R->done = 1; R->treach = malloc(4 * ht); memcpy(R->treach, tr, 4 * ht); R->oreach = malloc(4 * ho); memcpy(R->oreach, orc, 4 * ho); }
    float *res = calloc((size_t)52 * ht, sizeof(float));
    dispatch_apply(52, dispatch_get_global_queue(0, 0), ^(size_t c) {
      if (!n->ch[c]) return;
      size_t m2 = atop;
      float *t2 = alloc(ht), *o2 = alloc(ho);
      for (int i = 0; i < ht; i++) t2[i] = blocks(t, i, c) ? 0 : tr[i];
      for (int j = 0; j < ho; j++) o2[j] = blocks(1 - t, j, c) ? 0 : orc[j];
      cfr(n->ch[c], t, t2, o2, res + c * ht, mode);
      atop = m2;
    });
    memset(out, 0, sizeof(float) * ht);
    for (int c = 0; c < 52; c++) if (n->ch[c]) for (int i = 0; i < ht; i++) if (!blocks(t, i, c)) out[i] += w * res[c * ht + i];
    free(res); atop = mark; return;
  }
  if (n->type == CHANCE) {
    int k = 52 - n->nb - 4; float w = 1.0f / k;
    if (mode == 1 && n->q >= 0) { QRec *R = &qr[n->q][t]; R->done = 1; R->treach = malloc(4 * ht); memcpy(R->treach, tr, 4 * ht); R->oreach = malloc(4 * ho); memcpy(R->oreach, orc, 4 * ho); }
    memset(out, 0, sizeof(float) * ht);
    float *t2 = alloc(ht), *o2 = alloc(ho), *v = alloc(ht);
    for (int c = 0; c < 52; c++) {
      if (!n->ch[c]) continue;
      for (int i = 0; i < ht; i++) t2[i] = blocks(t, i, c) ? 0 : tr[i];
      for (int j = 0; j < ho; j++) o2[j] = blocks(1 - t, j, c) ? 0 : orc[j];
      cfr(n->ch[c], t, t2, o2, v, mode);
      for (int i = 0; i < ht; i++) if (!blocks(t, i, c)) out[i] += w * v[i];
    }
    atop = mark; return;
  }
  int p = n->player, A = n->nact, hp = nh[p];
  float *s = alloc(A * hp);
  strat(n, s, mode != 0);
  if (p == t) {
    float *v = alloc(A * ht), *r2 = alloc(ht);
    for (int a = 0; a < A; a++) {
      for (int i = 0; i < ht; i++) r2[i] = tr[i] * s[a * ht + i];
      cfr(n->ch[a], t, r2, orc, v + a * ht, mode);
    }
    for (int i = 0; i < ht; i++) {
      float x = 0;
      if (mode == 2) { x = -1e30f; for (int a = 0; a < A; a++) if (v[a * ht + i] > x) x = v[a * ht + i]; }
      else for (int a = 0; a < A; a++) x += s[a * ht + i] * v[a * ht + i];
      out[i] = x;
    }
    if (mode == 0) for (int a = 0; a < A; a++) for (int i = 0; i < ht; i++) {
      float *r = &n->reg[a * ht + i]; *r = *r * (*r > 0 ? dPos : dNeg) + v[a * ht + i] - out[i];
      float *q = &n->ssum[a * ht + i]; *q = *q * dStr + tr[i] * s[a * ht + i];
    }
    if (mode == 1 && n->q >= 0) {
      QRec *R = &qr[n->q][t]; R->done = 1;
      R->treach = malloc(4 * ht); memcpy(R->treach, tr, 4 * ht);
      R->oreach = malloc(4 * ho); memcpy(R->oreach, orc, 4 * ho);
      R->strat = malloc(4 * A * ht); memcpy(R->strat, s, 4 * A * ht);
      for (int a = 0; a < A; a++) { R->ev[a] = malloc(4 * ht); memcpy(R->ev[a], v + a * ht, 4 * ht); }
    }
  } else {
    float *o2 = alloc(ho), *v = alloc(ht);
    memset(out, 0, sizeof(float) * ht);
    for (int a = 0; a < A; a++) {
      for (int j = 0; j < ho; j++) o2[j] = orc[j] * s[a * ho + j];
      cfr(n->ch[a], t, tr, o2, v, mode);
      for (int i = 0; i < ht; i++) out[i] += v[i];
    }
  }
  if (mode == 1 && n->q >= 0 && p != t) { // record ranges for queries at the other player's turn too
    QRec *R = &qr[n->q][t]; R->done = 1;
    R->treach = malloc(4 * ht); memcpy(R->treach, tr, 4 * ht);
    R->oreach = malloc(4 * ho); memcpy(R->oreach, orc, 4 * ho);
  }
  atop = mark;
}
// chance-node queries: record both players' reach
static int nq; static char qpath[64][256]; static Node *qnode[64];


static int cardOf(const char *s) { const char *R = "23456789TJQKA", *S = "shdc"; return (int)(strchr(R, s[0]) - R) * 4 + (int)(strchr(S, s[1]) - S); }

int main(int argc, char **argv) {
  FILE *f = fopen(argv[1], "r"); char tok[256];
  memset(maxr, 0, sizeof maxr);
  while (fscanf(f, "%255s", tok) == 1) {
    if (!strcmp(tok, "board")) { fscanf(f, "%d", &nb0); for (int i = 0; i < nb0; i++) fscanf(f, "%d", &board0[i]); }
    else if (!strcmp(tok, "pot")) fscanf(f, "%f", &P0);
    else if (!strcmp(tok, "stack")) fscanf(f, "%f", &STACK);
    else if (!strcmp(tok, "iters")) fscanf(f, "%d", &iters);
    else if (!strcmp(tok, "thresh")) fscanf(f, "%f", &thresh);
    else if (!strcmp(tok, "street")) { // street <0..2> nsizes s.. nraise r.. allin maxraises
      int s; fscanf(f, "%d", &s); fscanf(f, "%d", &nsz[s]); for (int k = 0; k < nsz[s]; k++) fscanf(f, "%f", &sz[s][k]);
      fscanf(f, "%d", &nrz[s]); for (int k = 0; k < nrz[s]; k++) fscanf(f, "%f", &rz[s][k]);
      fscanf(f, "%d %d", &allinOpt[s], &maxr[s]);
    } else if (!strcmp(tok, "range")) {
      int p, n; fscanf(f, "%d %d", &p, &n); nh[p] = 0;
      for (int i = 0; i < n; i++) { int a, b; float w; fscanf(f, "%d %d %f", &a, &b, &w);
        int bad = 0; for (int j = 0; j < nb0; j++) if (board0[j] == a || board0[j] == b) bad = 1;
        if (bad || w <= 0) continue; hc[p][nh[p]][0] = a; hc[p][nh[p]][1] = b; hw[p][nh[p]++] = w; }
    } else if (!strcmp(tok, "q")) { fscanf(f, " %255[^\n]", qpath[nq]); nq++; }
  }
  for (int p = 0; p < 2; p++) for (int i = 0; i < nh[p]; i++) {
    same[p][i] = -1;
    for (int j = 0; j < nh[1 - p]; j++) if ((hc[p][i][0] == hc[1 - p][j][0] && hc[p][i][1] == hc[1 - p][j][1]) || (hc[p][i][0] == hc[1 - p][j][1] && hc[p][i][1] == hc[1 - p][j][0])) same[p][i] = j;
  }
  float add[2] = {0, 0}, sb[2] = {0, 0};
  int street = nb0 - 3;
  Node *root = build(street, nb0, board0, add, sb, 0, 0, 0);
  fprintf(stderr, "nodes %ld action %ld mem %.0f MB hands %d %d\n", nNodes, nAct, memFloats * 4 / 1e6, nh[0], nh[1]);
  // mark query nodes: tokens are action labels, or a card like Td for a chance node
  for (int q = 0; q < nq; q++) {
    Node *n = root; char buf[256]; strcpy(buf, qpath[q]);
    for (char *t = strtok(buf, " "); t && n; t = strtok(NULL, " ")) {
      if (!strcmp(t, "-")) continue;
      if (n->type == CHANCE) { n = n->ch[cardOf(t)]; continue; }
      Node *nx = NULL; for (int a = 0; a < n->nact; a++) if (!strcmp(n->lab[a], t)) nx = n->ch[a];
      n = nx;
    }
    if (!n) { fprintf(stderr, "bad query %s\n", qpath[q]); return 1; }
    n->q = q; qnode[q] = n;
  }
  float *v = malloc(4 * MAXH);
  for (int it = 1; it <= iters; it++) {
    double a = pow(it, 1.5); dPos = (float)(a / (a + 1)); dNeg = 0.5f; dStr = (float)pow((double)it / (it + 1), 2);
    for (int t = 0; t < 2; t++) cfr(root, t, hw[t], hw[1 - t], v, 0);
    if (it % 50 == 0 || it == iters) {
      double br = 0;
      for (int t = 0; t < 2; t++) {
        float *tot = malloc(4 * MAXH); cfr(root, t, hw[t], hw[1 - t], v, 2); validMass(t, hw[1 - t], tot, root);
        double num = 0, den = 0; for (int i = 0; i < nh[t]; i++) { num += hw[t][i] * v[i]; den += hw[t][i] * tot[i]; }
        br += num / den; free(tot);
      }
      fprintf(stderr, "iter %d exploitability %.3f%% pot\n", it, (br - P0) / 2 / P0 * 100);
    }
  }
  for (int t = 0; t < 2; t++) cfr(root, t, hw[t], hw[1 - t], v, 1);
  // output: per query, the node, both reaches, and for the acting player strategy and EV per action (chips, normalized by opponent mass)
  printf("{\"queries\":[");
  for (int q = 0; q < nq; q++) {
    Node *n = qnode[q];
    printf("%s{\"path\":\"%s\",\"type\":%d,\"player\":%d,\"pot\":%.3f,\"add\":[%.3f,%.3f],\"board\":[", q ? "," : "", qpath[q], n->type, n->player, P0 + n->add[0] + n->add[1], n->add[0], n->add[1]);
    for (int i = 0; i < n->nb; i++) printf("%s%d", i ? "," : "", n->board[i]);
    printf("],\"labels\":[");
    if (n->type == ACT) for (int a = 0; a < n->nact; a++) printf("%s\"%s\"", a ? "," : "", n->lab[a]);
    printf("],\"hands\":[");
    for (int p = 0; p < 2; p++) {
      printf("%s[", p ? "," : "");
      // reach of player p is recorded as treach when t == p
      QRec *R = &qr[q][p];
      float *tot = malloc(4 * MAXH);
      validMass(p, qr[q][1 - p].treach, tot, n);
      for (int i = 0; i < nh[p]; i++) {
        printf("%s[%d,%d,%.5f", i ? "," : "", hc[p][i][0], hc[p][i][1], R->treach ? R->treach[i] : 0);
        if (n->type == ACT && n->player == p && R->strat) {
          printf(",[");
          for (int a = 0; a < n->nact; a++) printf("%s%.4f", a ? "," : "", R->strat[a * nh[p] + i]);
          printf("],[");
          for (int a = 0; a < n->nact; a++) printf("%s%.3f", a ? "," : "", tot[i] > 1e-9 ? R->ev[a][i] / tot[i] : 0);
          printf("]");
        }
        printf("]");
      }
      printf("]"); free(tot);
    }
    printf("]}");
  }
  printf("]}\n");
  return 0;
}
