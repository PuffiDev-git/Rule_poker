#define SDL_MAIN_USE_CALLBACKS
#include <C:\Users\arczi\main\cpp\Rule poker\vendored\SDL\include\SDL3\SDL.h>
#include <C:\Users\arczi\main\cpp\Rule poker\vendored\SDL\include\SDL3\SDL_main.h>
#include <C:\Users\arczi\main\cpp\Rule poker\vendored\SDL3_mixer\include\SDL3_mixer\SDL_mixer.h>
#include <vector>
#include <algorithm>
#include <cstdio>
#include <cstring>

static uint64_t tickf = SDL_GetTicksNS();
static uint64_t tickl;
static float fps = 1000000000 / 60;

static const int w = 1390;
static const int h = 740;

static SDL_Window *win = NULL;
static SDL_Renderer *render = NULL;
static std::vector<SDL_Texture*> texture;
static std::vector<SDL_FRect> rect;
static MIX_Mixer *mixer = NULL;
static MIX_Track *tracks[2];

static struct {
    bool space = false;
}keys;

std::vector<const char*> path = 
{
"sprites\\background.png",
"sprites\\pokertable.png",
"sprites\\button_start.png",
"sprites\\button_quit.png",
"sprites\\role_poker.png",
"sprites\\cards\\BACK.png",
"sprites\\cards\\1-C.png",
"sprites\\cards\\1-D.png",
"sprites\\cards\\1-H.png",
"sprites\\cards\\1-P.png",
"sprites\\cards\\2-C.png",
"sprites\\cards\\2-D.png",
"sprites\\cards\\2-H.png",
"sprites\\cards\\2-P.png",
"sprites\\cards\\3-C.png",
"sprites\\cards\\3-D.png",
"sprites\\cards\\3-H.png",
"sprites\\cards\\3-P.png",
"sprites\\cards\\4-C.png",
"sprites\\cards\\4-D.png",
"sprites\\cards\\4-H.png",
"sprites\\cards\\4-P.png",
"sprites\\cards\\5-C.png",
"sprites\\cards\\5-D.png",
"sprites\\cards\\5-H.png",
"sprites\\cards\\5-P.png",
"sprites\\cards\\6-C.png",
"sprites\\cards\\6-D.png",
"sprites\\cards\\6-H.png",
"sprites\\cards\\6-P.png",
"sprites\\cards\\7-C.png",
"sprites\\cards\\7-D.png",
"sprites\\cards\\7-H.png",
"sprites\\cards\\7-P.png",
"sprites\\cards\\8-C.png",
"sprites\\cards\\8-D.png",
"sprites\\cards\\8-H.png",
"sprites\\cards\\8-P.png",
"sprites\\cards\\9-C.png",
"sprites\\cards\\9-D.png",
"sprites\\cards\\9-H.png",
"sprites\\cards\\9-P.png",
"sprites\\cards\\10-C.png",
"sprites\\cards\\10-D.png",
"sprites\\cards\\10-H.png",
"sprites\\cards\\10-P.png",
"sprites\\cards\\A-C.png",
"sprites\\cards\\A-D.png",
"sprites\\cards\\A-H.png",
"sprites\\cards\\A-P.png",
"sprites\\cards\\J-C.png",
"sprites\\cards\\J-D.png",
"sprites\\cards\\J-H.png",
"sprites\\cards\\J-P.png",
"sprites\\cards\\JOKER.png",
"sprites\\cards\\K-C.png",
"sprites\\cards\\K-D.png",
"sprites\\cards\\K-H.png",
"sprites\\cards\\K-P.png",
"sprites\\cards\\Q-C.png",
"sprites\\cards\\Q-D.png",
"sprites\\cards\\Q-H.png",
"sprites\\cards\\Q-P.png"
};

static struct 
{
    int money = 500;   // zetony gracza
    int call = 10;     // podstawowe ante i minimalne podbicie
    bool fold = false;
} poker;

/* =====================================================================
   KARTY I OCENA UKLADOW
   ===================================================================== */
// ---EVAL-BEGIN---
struct Card { int rank; int suit; };   // rank 2..14 (14 = As), 0 = Dzoker; suit 0=C 1=D 2=H 3=P

static const char *catName[9] = {"High card", "Pair", "Two pair", "Three of a kind", "Straight", "Flush", "Full house", "Four of a kind", "Straight flush"};

// wartosc piatki kart: kategoria (0-8) w wyzszych bitach, potem rangi
static long long eval5(const Card *c)
{
    int cnt[15] = {0};
    bool flush = true;
    for(int i = 0; i < 5; i++)
    {
        cnt[c[i].rank]++;
        if(c[i].suit != c[0].suit) flush = false;
    }
    int r[5];
    int n = 0;
    for(int k = 4; k >= 1; k--)
        for(int v = 14; v >= 2; v--)
            if(cnt[v] == k)
                for(int j = 0; j < k; j++) r[n++] = v;

    int top = cnt[r[0]];
    int second = cnt[r[3]];
    int third = cnt[r[2]];

    bool straight = false;
    if(r[0] > r[1] && r[1] > r[2] && r[2] > r[3] && r[3] > r[4])
    {
        if(r[0] - r[4] == 4) straight = true;
        else if(r[0] == 14 && r[1] == 5 && r[2] == 4 && r[3] == 3 && r[4] == 2)
        {
            straight = true; // strit A-2-3-4-5
            r[0] = 5; r[1] = 4; r[2] = 3; r[3] = 2; r[4] = 1;
        }
    }
    int cat;
    if(straight && flush) cat = 8;
    else if(top == 4) cat = 7;
    else if(top == 3 && second == 2) cat = 6;
    else if(flush) cat = 5;
    else if(straight) cat = 4;
    else if(top == 3) cat = 3;
    else if(top == 2) cat = (third == 2) ? 2 : 1;
    else cat = 0;

    long long s = cat;
    for(int i = 0; i < 5; i++) s = s * 16 + r[i];
    return s;
}

static int bitCount(int m)
{
    int c = 0;
    while(m) { c += m & 1; m >>= 1; }
    return c;
}

// najlepsza piatka z 5-7 kart (dzoker zastepuje dowolna karte, ktorej jeszcze nie ma w zestawie)
static long long bestHand(std::vector<Card> cs)
{
    int n = (int)cs.size();
    int jk = -1;
    for(int i = 0; i < n; i++) if(cs[i].rank == 0) jk = i;
    long long best = -1;
    if(jk >= 0)
    {
        for(int rk = 2; rk <= 14; rk++)
            for(int su = 0; su < 4; su++)
            {
                bool used = false;
                for(int i = 0; i < n; i++)
                    if(i != jk && cs[i].rank == rk && cs[i].suit == su) used = true;
                if(used) continue;
                std::vector<Card> t = cs;
                t[jk].rank = rk;
                t[jk].suit = su;
                best = std::max(best, bestHand(t));
            }
        return best;
    }
    for(int m = 0; m < (1 << n); m++)
    {
        if(bitCount(m) != 5) continue;
        Card hnd[5];
        int k = 0;
        for(int i = 0; i < n; i++) if(m & (1 << i)) hnd[k++] = cs[i];
        best = std::max(best, eval5(hnd));
    }
    return best;
}

static const char *handName(long long s)
{
    int cat = (int)(s >> 20);
    if(cat == 8 && ((s >> 16) & 15) == 14) return "Royal flush";
    return catName[cat];
}
// ---EVAL-END---

// indeks tekstury karty w tablicy "path"
static int cardTex(const Card &c)
{
    if(c.rank == 0) return 54; // JOKER
    int base;
    switch(c.rank)
    {
        case 11: base = 50; break; // J
        case 12: base = 59; break; // Q
        case 13: base = 55; break; // K
        case 14: base = 46; break; // A
        default: base = 6 + (c.rank - 1) * 4; break; // 2..10
    }
    return base + c.suit;
}

/* =====================================================================
   ZASADY (11) I PROGI
   ===================================================================== */
// Zasada n jest aktywna, gdy stage == n (stage 0 = zwykly poker).
// Zmieniaj progi tutaj. Gdy zetony graczami osiagna thr[i], wlacza sie zasada i+1.
// Gdy gracz osiagnie winGoal - wygrywa.
static const int thr[11] = {600, 700, 800, 900, 1000, 1100, 1200, 1300, 1400, 1500, 1600};
static const int winGoal = 2000;

static const char *ruleName[12] = {
    "Regular poker",
    "Higher minimum raise (50)",
    "Raise only - no folding or checking",
    "Middle community card is hidden",
    "High ante (50)",
    "Joker - wild card",
    "No raising - ante 40",
    "Both outer community cards hidden",
    "One of your hole cards is hidden",
    "Minimum raise = half the pot",
    "Raising is all-in only",
    "Reversed hands - weakest hand wins"
};

/* =====================================================================
   STAN GRY
   ===================================================================== */
enum Phase { PH_BET, PH_RUNOUT, PH_RESULT, PH_OVER, PH_WIN };

static Phase phase = PH_BET;
static bool started = false;
static bool newRuleFlag = false;
static bool revealAll = false;
static int stage = 0;
static int handNo = 0;
static int street = 0;      // 0 preflop, 1 flop, 2 turn, 3 river
static int turn = 0;        // 0 gracz, 1 przeciwnik
static int aiTimer = 0;
static int runTimer = 0;
static int raises = 0;
static int raiseBy = 10;
static int pBet = 0, aBet = 0;   // stawki w biezacej rundzie licytacji
static int pTot = 0, aTot = 0;   // wszystko co kazdy wlozyl w te reke
static bool acted[2] = {false, false};
static Card pc[2], ac[2], comm[5];
static char msg1[200] = "", msg2[200] = "", lastAct[200] = "";

static SDL_FRect btnFold  = {350, 672, 130, 44};
static SDL_FRect btnCall  = {490, 672, 160, 44};
static SDL_FRect btnRaise = {660, 672, 170, 44};
static SDL_FRect btnMinus = {840, 672, 44, 44};
static SDL_FRect btnPlus  = {890, 672, 44, 44};
static SDL_FRect btnAll   = {940, 672, 100, 44};
static SDL_FRect btnNext  = {595, 455, 200, 44};
static SDL_FRect btnAgain = {595, 400, 200, 50};
static const int commRect[5] = {8, 7, 6, 9, 10}; // lewa-lewa, lewa, srodek, prawa, prawa-prawa
static const SDL_FRect oppRect[2] = {{625, 110, 60, 80}, {705, 110, 60, 80}};

static bool R(int n) { return stage == n; }
static int potNow() { return pTot + aTot; }
static int ante()
{
    if(R(4)) return 50;
    if(R(6)) return 40;
    return poker.call;
}
static int minRaise()
{
    if(R(1)) return 50;
    if(R(9))
    {
        int v = ((potNow() / 2 + 9) / 10) * 10;
        return std::max(poker.call, v);
    }
    return poker.call;
}
static bool raiseAllowed() { return !R(6); }
static int dealtCount() { return street == 0 ? 0 : street + 2; }

static bool hiddenComm(int i)
{
    if(revealAll) return false;
    if(R(3) && i == 2) return true;
    if(R(7) && (i == 0 || i == 4)) return true;
    return false;
}

static void flipSound() { MIX_PlayTrack(tracks[1], 0); }

struct Legal { bool fold, call, raise; int toCall, minBy, maxBy; };

static Legal legal()
{
    Legal L;
    int need = std::max(0, aBet - pBet);
    L.toCall = std::min(need, poker.money);
    L.maxBy = poker.money - L.toCall;
    L.raise = raiseAllowed() && L.maxBy > 0 && raises < 3;
    L.minBy = R(10) ? L.maxBy : std::min(minRaise(), L.maxBy);
    L.fold = need > 0 && !R(2);
    L.call = !(R(2) && L.raise);
    return L;
}

static void clampRaise(const Legal &L)
{
    if(!L.raise) return;
    if(R(10)) raiseBy = L.maxBy;
    else raiseBy = std::max(L.minBy, std::min(raiseBy, L.maxBy));
}

/* =====================================================================
   PRZEBIEG RECE
   ===================================================================== */
static void endHand()
{
    newRuleFlag = false;
    if(poker.money >= winGoal) { phase = PH_WIN; return; }
    while(stage < 11 && poker.money >= thr[stage]) { stage++; newRuleFlag = true; }
    if(poker.money <= 0) { poker.money = 0; phase = PH_OVER; return; }
    phase = PH_RESULT;
}

static void showdown()
{
    revealAll = true;
    std::vector<Card> p, a;
    p.push_back(pc[0]); p.push_back(pc[1]);
    a.push_back(ac[0]); a.push_back(ac[1]);
    for(int i = 0; i < 5; i++) { p.push_back(comm[i]); a.push_back(comm[i]); }
    long long sp = bestHand(p), sa = bestHand(a);
    int cmp = (sp > sa) - (sp < sa);
    if(R(11)) cmp = -cmp;
    if(cmp > 0)
    {
        poker.money += potNow();
        snprintf(msg1, sizeof(msg1), "YOU WIN the pot of %d!", potNow());
    }
    else if(cmp < 0)
    {
        snprintf(msg1, sizeof(msg1), "Opponent wins the pot of %d.", potNow());
    }
    else
    {
        poker.money += pTot;
        snprintf(msg1, sizeof(msg1), "TIE - everyone gets their chips back.");
    }
    snprintf(msg2, sizeof(msg2), "You: %s   |   Opponent: %s", handName(sp), handName(sa));
    endHand();
}

static void startBetting()
{
    pBet = aBet = 0;
    acted[0] = acted[1] = false;
    raises = 0;
    turn = (handNo % 2 == 0) ? 0 : 1;
    aiTimer = 45;
    raiseBy = minRaise();
}

static void endRound()
{
    street++;
    flipSound();
    if(street >= 4) { showdown(); return; }
    if(poker.money <= 0) { phase = PH_RUNOUT; runTimer = 70; return; }
    startBetting();
}

static void afterAction(int who)
{
    if(acted[0] && acted[1] && pBet == aBet) { endRound(); return; }
    turn = 1 - who;
    if(turn == 1) aiTimer = 45;
}

static void startHand()
{
    std::vector<Card> d;
    for(int rk = 2; rk <= 14; rk++)
        for(int su = 0; su < 4; su++)
        {
            Card c; c.rank = rk; c.suit = su;
            d.push_back(c);
        }
    if(R(5)) { Card j; j.rank = 0; j.suit = 0; d.push_back(j); }
    for(int i = (int)d.size() - 1; i > 0; i--) std::swap(d[i], d[SDL_rand(i + 1)]);
    pc[0] = d[0]; pc[1] = d[1];
    ac[0] = d[2]; ac[1] = d[3];
    for(int i = 0; i < 5; i++) comm[i] = d[4 + i];

    handNo++;
    street = 0;
    revealAll = false;
    newRuleFlag = false;
    msg1[0] = msg2[0] = lastAct[0] = 0;

    int a = std::min(ante(), poker.money);
    poker.money -= a;
    pTot = aTot = a;
    pBet = aBet = 0;
    raises = 0;
    flipSound();
    phase = PH_BET;
    if(poker.money <= 0) { phase = PH_RUNOUT; runTimer = 70; }
    else startBetting();
}

static void newGame()
{
    poker.money = 500;
    stage = 0;
    handNo = 0;
    started = true;
    startHand();
}

/* =====================================================================
   AKCJE GRACZA
   ===================================================================== */
static void putChips(int amount)
{
    poker.money -= amount;
    pBet += amount;
    pTot += amount;
}

static void playerFold()
{
    Legal L = legal();
    if(!L.fold) return;
    revealAll = true;
    snprintf(msg1, sizeof(msg1), "You fold. Opponent takes the pot of %d.", potNow());
    msg2[0] = 0;
    endHand();
}

static void playerCall()
{
    Legal L = legal();
    if(!L.call) return;
    putChips(L.toCall);
    acted[0] = true;
    if(L.toCall > 0) snprintf(lastAct, sizeof(lastAct), "You: call (%d)", L.toCall);
    else snprintf(lastAct, sizeof(lastAct), "You: check");
    afterAction(0);
}

static void playerRaise()
{
    Legal L = legal();
    if(!L.raise) return;
    clampRaise(L);
    putChips(L.toCall + raiseBy);
    raises++;
    acted[0] = true;
    acted[1] = false;
    snprintf(lastAct, sizeof(lastAct), "You: raise by %d", raiseBy);
    afterAction(0);
}

/* =====================================================================
   PRZECIWNIK (AI)
   ===================================================================== */
static float aiStrength()
{
    int d = dealtCount();
    float s = 0.3f;
    if(d == 0)
    {
        if(ac[0].rank == 0 || ac[1].rank == 0) s = 0.85f;
        else
        {
            int hi = std::max(ac[0].rank, ac[1].rank);
            int lo = std::min(ac[0].rank, ac[1].rank);
            s = (hi + lo) / 28.0f * 0.6f;
            if(hi == lo) s += 0.3f;
            if(ac[0].suit == ac[1].suit) s += 0.04f;
            if(hi - lo <= 2) s += 0.03f;
        }
    }
    else
    {
        std::vector<Card> v;
        v.push_back(ac[0]); v.push_back(ac[1]);
        for(int i = 0; i < d; i++) v.push_back(comm[i]);
        long long sc = bestHand(v);
        int cat = (int)(sc >> 20);
        static const float t[9] = {0.2f, 0.45f, 0.65f, 0.75f, 0.82f, 0.86f, 0.92f, 0.98f, 1.0f};
        s = t[cat];
        if(cat == 0) s += ((sc >> 16) & 15) / 60.0f;
    }
    if(R(11)) s = 1.0f - s; // odwrocone uklady
    return s;
}

static void aiAct()
{
    int toCall = std::max(0, pBet - aBet);
    float s = aiStrength() + (SDL_randf() - 0.5f) * 0.2f;
    int maxBy = poker.money; // tyle gracz jest w stanie dolozyc
    bool canRaise = raiseAllowed() && raises < 3 && maxBy > 0;
    int action; // 0 pas, 1 czekaj/wyrownaj, 2 podbij
    if(toCall > 0)
    {
        float odds = (float)toCall / (float)(potNow() + toCall);
        if(canRaise && s > 0.78f && SDL_randf() < 0.7f) action = 2;
        else if(s > 0.28f + odds * 0.7f) action = 1;
        else action = 0;
    }
    else
    {
        if(canRaise && (s > 0.62f || SDL_randf() < 0.08f)) action = 2;
        else action = 1;
    }

    if(action == 0)
    {
        revealAll = true;
        poker.money += potNow();
        snprintf(msg1, sizeof(msg1), "Opponent folds! You win the pot of %d.", potNow());
        msg2[0] = 0;
        endHand();
        return;
    }
    if(action == 1)
    {
        aTot += toCall;
        aBet = pBet;
        acted[1] = true;
        if(toCall > 0) snprintf(lastAct, sizeof(lastAct), "Opponent: calls (%d)", toCall);
        else snprintf(lastAct, sizeof(lastAct), "Opponent: checks");
        afterAction(1);
        return;
    }
    int minBy = R(10) ? maxBy : std::min(minRaise(), maxBy);
    int by = R(10) ? maxBy : minBy * (1 + SDL_rand(3));
    by = std::max(minBy, std::min(by, maxBy));
    int nb = pBet + by;
    aTot += nb - aBet;
    aBet = nb;
    raises++;
    acted[1] = true;
    acted[0] = false;
    snprintf(lastAct, sizeof(lastAct), "Opponent: raises by %d", by);
    afterAction(1);
}

static void updateGame()
{
    if(phase == PH_BET && turn == 1)
    {
        if(--aiTimer <= 0) aiAct();
    }
    else if(phase == PH_RUNOUT)
    {
        if(--runTimer <= 0)
        {
            street++;
            flipSound();
            if(street >= 4) showdown();
            else runTimer = 70;
        }
    }
}

/* =====================================================================
   RYSOWANIE
   ===================================================================== */
static void text(float x, float y, float s, const char *str, Uint8 r = 255, Uint8 g = 255, Uint8 b = 255)
{
    SDL_SetRenderScale(render, s, s);
    SDL_SetRenderDrawColor(render, 0, 0, 0, 255);
    SDL_RenderDebugText(render, (x + 1) / s, (y + 1) / s, str);
    SDL_SetRenderDrawColor(render, r, g, b, 255);
    SDL_RenderDebugText(render, x / s, y / s, str);
    SDL_SetRenderScale(render, 1.0f, 1.0f);
}

static void ctext(float cx, float y, float s, const char *str, Uint8 r = 255, Uint8 g = 255, Uint8 b = 255)
{
    float wd = (float)strlen(str) * 8.0f * s;
    text(cx - wd / 2, y, s, str, r, g, b);
}

static void drawButton(const SDL_FRect &r, const char *label, bool enabled)
{
    SDL_SetRenderDrawColor(render, enabled ? 25 : 55, enabled ? 90 : 55, enabled ? 45 : 55, 235);
    SDL_RenderFillRect(render, &r);
    SDL_SetRenderDrawColor(render, enabled ? 235 : 110, enabled ? 235 : 110, enabled ? 235 : 110, 255);
    SDL_RenderRect(render, &r);
    if(enabled) ctext(r.x + r.w / 2, r.y + (r.h - 12) / 2, 1.5f, label);
    else ctext(r.x + r.w / 2, r.y + (r.h - 12) / 2, 1.5f, label, 130, 130, 130);
}

static void drawCardAt(const Card &c, bool up, const SDL_FRect &r)
{
    SDL_RenderTexture(render, texture.at(up ? cardTex(c) : 5), NULL, &r);
}

static void renderGame()
{
    char buf[256];
    SDL_SetRenderDrawBlendMode(render, SDL_BLENDMODE_BLEND);

    // pasek z aktualna zasada
    snprintf(buf, sizeof(buf), "RULE %d/11: %s", stage, ruleName[stage]);
    ctext(w / 2.0f, 16, 2.0f, buf, 255, 220, 80);

    // panel z zetonami
    SDL_FRect hud = {60, 60, 330, 78};
    SDL_SetRenderDrawColor(render, 0, 0, 0, 150);
    SDL_RenderFillRect(render, &hud);
    snprintf(buf, sizeof(buf), "Chips: %d", poker.money);
    text(70, 68, 2.0f, buf, 255, 235, 120);
    snprintf(buf, sizeof(buf), "Goal: %d", winGoal);
    text(70, 94, 1.5f, buf);
    if(stage < 11) snprintf(buf, sizeof(buf), "Next rule at: %d", thr[stage]);
    else snprintf(buf, sizeof(buf), "Final rule! Reach %d", winGoal);
    text(70, 114, 1.5f, buf);

    // karty przeciwnika
    ctext(695, 94, 1.0f, "Opponent");
    for(int i = 0; i < 2; i++) drawCardAt(ac[i], revealAll, oppRect[i]);

    // karty wspolne
    int d = dealtCount();
    for(int i = 0; i < 5; i++)
    {
        const SDL_FRect &cr = rect.at(commRect[i]);
        if(i < d) drawCardAt(comm[i], !hiddenComm(i), cr);
        else
        {
            SDL_SetRenderDrawColor(render, 255, 255, 255, 70);
            SDL_RenderRect(render, &cr);
        }
    }

    // pula
    int need = std::max(0, aBet - pBet);
    if(phase == PH_BET && need > 0) snprintf(buf, sizeof(buf), "Pot: %d   To call: %d", potNow(), need);
    else snprintf(buf, sizeof(buf), "Pot: %d", potNow());
    ctext(695, 246, 2.0f, buf, 255, 235, 120);

    // karty gracza (SPACJA = podglad)
    bool peek = keys.space || revealAll;
    drawCardAt(pc[0], peek, rect.at(4));
    drawCardAt(pc[1], R(8) ? revealAll : peek, rect.at(5));

    // ostatnia akcja / status
    ctext(695, 626, 2.0f, lastAct);
    if(phase == PH_BET)
    {
        if(turn == 0) ctext(695, 650, 1.5f, "Your turn", 120, 255, 120);
        else ctext(695, 650, 1.5f, "Opponent is thinking...", 200, 200, 200);
    }

    // przyciski
    Legal L = legal();
    bool myTurn = (phase == PH_BET && turn == 0);
    clampRaise(L);
    int step = (minRaise() >= 50) ? 50 : 10;
    (void)step;
    drawButton(btnFold, "Fold", myTurn && L.fold);
    if(L.toCall > 0) snprintf(buf, sizeof(buf), "Call %d", L.toCall);
    else snprintf(buf, sizeof(buf), "Check");
    drawButton(btnCall, buf, myTurn && L.call);
    if(L.raise) snprintf(buf, sizeof(buf), "Raise +%d", raiseBy);
    else snprintf(buf, sizeof(buf), "Raise");
    drawButton(btnRaise, buf, myTurn && L.raise);
    drawButton(btnMinus, "-", myTurn && L.raise && !R(10));
    drawButton(btnPlus, "+", myTurn && L.raise && !R(10));
    drawButton(btnAll, "All-in", myTurn && L.raise && !R(10));
    ctext(695, 724, 1.0f, "SPACE - peek at cards | F fold | C check/call | R raise | UP/DOWN amount | ESC menu", 220, 220, 220);

    // panel wyniku reki
    if(phase == PH_RESULT)
    {
        SDL_FRect pn = {395, 365, 600, 80};
        SDL_SetRenderDrawColor(render, 0, 0, 0, 190);
        SDL_RenderFillRect(render, &pn);
        ctext(695, 373, 2.0f, msg1, 255, 235, 120);
        ctext(695, 397, 1.5f, msg2);
        if(newRuleFlag)
        {
            snprintf(buf, sizeof(buf), "NEW RULE %d: %s", stage, ruleName[stage]);
            ctext(695, 419, 1.5f, buf, 255, 130, 80);
        }
        drawButton(btnNext, "Next hand", true);
    }
    // koniec gry
    if(phase == PH_OVER || phase == PH_WIN)
    {
        SDL_FRect all = {0, 0, (float)w, (float)h};
        SDL_SetRenderDrawColor(render, 0, 0, 0, 200);
        SDL_RenderFillRect(render, &all);
        if(phase == PH_WIN)
        {
            ctext(695, 250, 4.0f, "YOU WIN!", 120, 255, 120);
            snprintf(buf, sizeof(buf), "You collected %d chips and beat every rule.", poker.money);
            ctext(695, 310, 2.0f, buf);
        }
        else
        {
            ctext(695, 250, 4.0f, "YOU LOST", 255, 100, 100);
            snprintf(buf, sizeof(buf), "You ran out of chips. You reached rule %d/11.", stage);
            ctext(695, 310, 2.0f, buf);
        }
        drawButton(btnAgain, "New game", true);
    }
}

/* =====================================================================
   AUDIO / SDL
   ===================================================================== */
bool init_mixer(MIX_Track **track, const char *path)
{
    char *str = NULL;
    if(mixer == NULL)
    {
        mixer = MIX_CreateMixerDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, NULL);
        if(mixer == NULL)
        {
            return false;
        }
    }
    SDL_asprintf(&str, "%s%s", SDL_GetBasePath(), path);
    MIX_Audio *audio = MIX_LoadAudio(mixer, str, true);
    if(audio == NULL)
    {
        return false;
    }
    *track = MIX_CreateTrack(mixer);
    if(*track == NULL)
    {
        return false;
    }
    MIX_SetTrackAudio(*track, audio);
    return true;
}
bool menu = true;

SDL_FRect mouse;
SDL_FRect buff;

SDL_AppResult SDL_AppInit(void **appstate, int argc, char **argv)
{
    char *str = NULL;
    if(!SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO))
    {
        SDL_Log("Error init SDL: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }
    if(!MIX_Init())
    {
        SDL_Log("Error init SDL_mixer: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }
    win = SDL_CreateWindow("main", w, h, 0);
    if(win == NULL)
    {
        SDL_Log("Error creating window: %s", SDL_GetError());
        return SDL_APP_FAILURE; 
    }
    render = SDL_CreateRenderer(win, NULL);
    if(render == NULL)
    {
        SDL_Log("Error creating renderer: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }
    SDL_SetRenderDrawBlendMode(render, SDL_BLENDMODE_BLEND);
    SDL_srand(0); // 0 = ziarno z czasu
    for(const char * r : path)
    {
        str = NULL;
        SDL_asprintf(&str, "%s%s", SDL_GetBasePath(), r);
        SDL_Texture *t = SDL_LoadTexture(render, str);
        if(t == NULL)
        {
            SDL_Log("Error loading texture: %s", SDL_GetError());
            return SDL_APP_FAILURE;
        }
        texture.push_back(t);
    }
    if(!init_mixer(&tracks[0], "music\\music.wav"))
    {
        SDL_Log("Error loadin track: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }
    else if(!init_mixer(&tracks[1], "music\\flip_card.wav"))
    {
        SDL_Log("Error loading track: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }
    if(!MIX_PlayTrack(tracks[0], -1))
    {
        SDL_Log("Error playing track: %s", SDL_GetError());
    }
    float wb, hb;
    //poker table
    SDL_GetTextureSize(texture.at(1), &wb, &hb);
    buff.h = hb;
    buff.w = wb;
    buff.x = 50;
    buff.y = 50;
    rect.push_back(buff);
    //play button
    SDL_GetTextureSize(texture.at(2), &wb, &hb);
    buff.h = hb;
    buff.w = wb;
    buff.x = 645;
    buff.y = 400;
    rect.push_back(buff);
    //quit button
    buff.h = hb;
    buff.w = wb;
    buff.x = 645;
    buff.y = 450;
    rect.push_back(buff);
    //logo
    SDL_GetTextureSize(texture.at(4), &wb, &hb);
    buff.h = hb + 120;
    buff.w = wb + 120;
    buff.x = 580;
    buff.y = 200;
    rect.push_back(buff);
    //card 1 
    buff.w = 60;
    buff.h = 80;
    buff.x = 625;
    buff.y = 540;
    rect.push_back(buff);
    //card 2
    buff.x = 705;
    buff.y = 540;
    rect.push_back(buff);
    //center card
    buff.x = 665;
    buff.y = 270;
    rect.push_back(buff);
    //center left card
    buff.x = 600;
    buff.y = 270;
    rect.push_back(buff);
    //center left left card
    buff.x = 535;
    buff.y = 270;
    rect.push_back(buff);
    //center right card
    buff.x = 730;
    buff.y = 270;
    rect.push_back(buff);
    //center right right card
    buff.x = 795;
    buff.y = 270;
    rect.push_back(buff);
    //background
    for(int x = 0; x < h; x += 16)
    {
        for(int i = 0; i < w; i += 16)
        {
            buff.h = 16;
            buff.w = 16;
            buff.x = i;
            buff.y = x;
            rect.push_back(buff);
        }
    }
    mouse.h = 1;
    mouse.w = 1;
    return SDL_APP_CONTINUE;
}

static bool inRect(const SDL_FPoint &p, const SDL_FRect &r) { return SDL_PointInRectFloat(&p, &r); }

static void gameClick(float x, float y)
{
    SDL_FPoint p = {x, y};
    if(phase == PH_BET && turn == 0)
    {
        Legal L = legal();
        clampRaise(L);
        int step = (minRaise() >= 50) ? 50 : 10;
        if(inRect(p, btnFold)) playerFold();
        else if(inRect(p, btnCall)) playerCall();
        else if(inRect(p, btnRaise)) playerRaise();
        else if(inRect(p, btnMinus)) { if(L.raise && !R(10)) raiseBy -= step; }
        else if(inRect(p, btnPlus)) { if(L.raise && !R(10)) raiseBy += step; }
        else if(inRect(p, btnAll)) { if(L.raise && !R(10)) raiseBy = L.maxBy; }
    }
    else if(phase == PH_RESULT)
    {
        if(inRect(p, btnNext)) startHand();
    }
    else if(phase == PH_OVER || phase == PH_WIN)
    {
        if(inRect(p, btnAgain)) newGame();
    }
}

SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *ev)
{
    if(ev->type == SDL_EVENT_QUIT)
    {
        return SDL_APP_SUCCESS;
    }
    if(ev->type == SDL_EVENT_MOUSE_BUTTON_DOWN)
    {
        if(ev->button.button == SDL_BUTTON_LEFT)
        {
            if(menu)
            {
                if(SDL_HasRectIntersectionFloat(&mouse, &rect.at(1)))
                {
                    if(!started) newGame();
                    menu = false;
                }
                if(SDL_HasRectIntersectionFloat(&mouse, &rect.at(2)))
                {
                    return SDL_APP_SUCCESS;
                }
            }
            else
            {
                gameClick(ev->button.x, ev->button.y);
            }
        }
    }
    if(ev->type == SDL_EVENT_KEY_DOWN && !ev->key.repeat)
    {
        SDL_Keycode k = ev->key.key;
        if(k == SDLK_SPACE){if(keys.space == false && !menu){flipSound();}keys.space = true;}
        if(k == SDLK_ESCAPE){menu = true;}
        if(!menu)
        {
            if(phase == PH_BET && turn == 0)
            {
                Legal L = legal();
                clampRaise(L);
                int step = (minRaise() >= 50) ? 50 : 10;
                if(k == SDLK_F) playerFold();
                else if(k == SDLK_C) playerCall();
                else if(k == SDLK_R) playerRaise();
                else if(k == SDLK_UP) { if(L.raise && !R(10)) raiseBy += step; }
                else if(k == SDLK_DOWN) { if(L.raise && !R(10)) raiseBy -= step; }
            }
            else if(phase == PH_RESULT && (k == SDLK_RETURN || k == SDLK_KP_ENTER)) startHand();
            else if((phase == PH_OVER || phase == PH_WIN) && (k == SDLK_RETURN || k == SDLK_KP_ENTER)) newGame();
        }
    }
    if(ev->type == SDL_EVENT_KEY_UP)
    {
        if(ev->key.key == SDLK_SPACE){if(keys.space == true && !menu){flipSound();}keys.space = false;}
    }
    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppIterate(void *appstate)
{
    SDL_GetMouseState(&mouse.x, &mouse.y);
    SDL_SetRenderDrawColor(render, 255, 255, 255, 255);
    SDL_RenderClear(render);
    int loop = 11; // pierwsze 11 prostokatow to stol, przyciski, logo i karty
    for(int x = 0; x < h; x += 16)
    {
        for(int i = 0; i < w; i += 16)
        {
            SDL_RenderTexture(render, texture.at(0), NULL, &rect.at(loop));
            loop++;
        }
    }
    SDL_RenderTexture(render, texture.at(1), NULL, &rect.at(0));
    if(menu)
    {
        SDL_RenderTexture(render, texture.at(4), NULL, &rect.at(3));
        SDL_RenderTexture(render, texture.at(2), NULL, &rect.at(1));
        SDL_RenderTexture(render, texture.at(3), NULL, &rect.at(2));
    }
    else
    {
        updateGame();
        renderGame();
    }
    SDL_RenderPresent(render);
    tickl = SDL_GetTicksNS();
    if(tickl - tickf < fps)
    {
        SDL_DelayNS(fps - (tickl - tickf));
    }
    tickf = SDL_GetTicksNS();
    return SDL_APP_CONTINUE;
}

void SDL_AppQuit(void *appstate, SDL_AppResult result)
{
    MIX_Quit();
}