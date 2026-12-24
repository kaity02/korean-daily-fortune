// Chooses the painting from the words, using the meanings these subjects carry in Korean folk painting.
#pragma once
#include <cstring>
#include "decor.h"
struct Theme { Orn art; const char* words[26]; };
static const Theme THEMES[] = {
  {O_PLUM,      {"시작", "피어", "꽃 피"}},          // beginnings, patience
  {O_MAGPIE,    {"소식", "반가운", "연락", "안부", "만남", "이야기를 듣", "귀를 열", "인사"}},                               // good news, visitors
  {O_CARP,      {"노력", "해내", "해낼", "꾸준", "보람", "인정", "도전", "마무리", "성실", "뿌듯", "술술", "물이", "계획"}}, // effort rewarded
  {O_PEONY,     {"복", "넉넉", "살림", "꾸밈", "꾸미", "예뻐", "고운", "선물", "꽃을 보", "작은 꽃", "소원", "욕심", "행운"}},          // prosperity, beauty
  {O_LOTUS,     {"고요", "맑아", "맑은", "맑게", "비우", "비워", "내려놓", "숨", "마음의 소리", "충전", "조용", "차분", "지나갈", "멈추", "천천히"}},      // calm
  {O_DUCKS,     {"가족", "사랑", "인연", "짝", "함께", "나눈", "나눠", "나누", "친구", "곁", "마음이 통", "아껴", "손을", "가까운 사람", "편한 사람", "정겨운", "믿을 만한"}}, // family, company
  {O_BOOKS,     {"배움", "배워", "좋은 생각", "새로운 생각", "생각이 깊", "생각이 톡톡", "생각은", "적어", "책", "문장", "쪽지", "직감", "정리", "정돈", "꼼꼼", "말이 빛", "솜씨", "약속", "질서", "실마리"}},  // learning, order
  {O_TIGER,     {"씩씩", "용기", "자신", "어깨", "나를 믿", "나답", "나다운", "내 편", "든든", "단단", "이끌어"}},          // courage
  {O_BUTTERFLY, {"웃", "즐거", "변화", "가볍", "바람", "상상", "노래", "음악", "기쁨", "행복", "환하", "환해", "칭찬", "햇살", "햇볕", "재미"}},            // joy, change
  {O_CRANE,     {"멀리", "넓", "길", "하늘", "발길", "산책", "걸", "한 걸음", "내일"}},                                           // far horizons
  {O_TEA,       {"차를", "차 한", "쉬", "휴식", "여유", "느긋", "포근", "따뜻한 것", "이불", "맛있", "편안", "일찍", "아침"}}};     // rest, warmth
static const Theme MONEY_THEMES[] = {
  {O_COINS,     {"엽전", "돈이", "수입", "용돈", "동전", "잔돈", "지폐", "대가", "좋은 값", "제값", "기회", "찾아올"}},              // money coming in
  {O_PIG,       {"저금", "모은", "모으", "아끼", "아낀", "아껴", "목돈", "알뜰", "절약", "새는 곳", "지갑", "목표", "통장"}},       // saving
  {O_TOAD,      {"복이", "복으로", "복을", "복이에요", "재물의 문", "뜻밖", "큰손", "덤", "부자", "지키는 힘", "제자리를"}},   // luck, a guardian of wealth
  {O_PERSIMMON, {"열매", "보람", "솜씨", "제철", "꾸준", "잘 먹", "재료", "재주", "좋은 날이에요", "씨앗", "건강", "지혜"}},           // harvest
  {O_TREASURE,  {"쌀독", "곳간", "채워", "채우", "넉넉", "재산", "쌓은", "살림", "가진 것", "집에 있는", "서랍", "약속된"}},        // plenty at home
  {O_BOOKS,     {"정리", "적어", "계획", "가계부", "예산", "서류", "문서", "영수증", "계산", "셈", "살펴", "확인", "배우", "의논", "규칙", "생각"}},   // keeping good accounts
  {O_PEONY,     {"꾸미", "선물", "고마", "감사", "나누", "나눠", "빛을", "좋은 그릇", "베푼"}},                                      // generosity, beauty
  {O_TEA,       {"차 한 잔", "쉬어", "쉬게", "내려놓", "숨을", "내일 해", "집밥", "재워", "천천히", "차분"}}};                        // no hurry
static const Theme LOVE_THEMES[] = {
  {O_KNOT,      {"이어", "인연", "엮", "전해", "통해", "통하", "다리가", "손을", "손길"}},                             // ties
  {O_GEESE,     {"약속", "믿음", "믿고", "변함", "한결", "지켜", "꼭 맞는", "짝", "단단", "기념일", "소중"}},                    // faithfulness
  {O_SHOES,     {"나란히", "같이 걸", "걸음", "나들이", "설레", "꽃 한", "다가가", "먼저 가", "선물", "예쁜", "함께할"}},              // side by side
  {O_TREES,     {"서로", "닮은", "기대면", "넓은 품", "함께 심은", "다름", "달라도", "깊어져", "존중", "내 편", "가까워", "사이가"}},       // two that grow together
  {O_BRIDGE,    {"저녁", "그리움", "보고 싶", "추억", "옛이야기", "사진", "오래된", "말하지 않아도", "눈빛", "떠올려", "거리"}},      // quiet evenings
  {O_DUCKS,     {"가족", "사랑", "다정", "안아", "곁", "토닥"}},                                                 // family
  {O_BUTTERFLY, {"웃", "즐거", "농담", "노래", "칭찬", "환한", "환하", "표정", "수다", "영화"}},                              // laughter
  {O_MAGPIE,    {"안부", "소식", "반가", "문자", "연락", "모임", "인사", "답장", "이름", "대화방"}},                                 // news
  {O_TEA,       {"차를", "밥", "반찬", "과일", "한 상", "맛있", "쉬", "쉬면", "따뜻한 차", "포근", "마주 앉"}},                       // a shared table
  {O_LOTUS,     {"서운함", "오해", "물러서", "들어 주", "내려놓", "숨을", "천천히 들", "느긋", "미뤄", "기다려", "양보", "부드럽게", "흘려", "조용"}}};   // patience
// Later texts break ties; n varies equal choices from day to day.
template <int N> static Orn themeOf(const Theme (&list)[N], const char* const* t, const int* weight, int count, long n, Orn other) {
  int best = -1, top = 0;
  for (int k = 0; k < N; k++) {
    const Theme& T = list[(k + n % N + N) % N]; int s = 0;
    for (int i = 0; i < count; i++) for (const char* w : T.words) if (w && strstr(t[i], w)) s += weight[i];
    if (s > top) { top = s; best = T.art; }
  }
  return best < 0 ? other : (Orn)best;
}
