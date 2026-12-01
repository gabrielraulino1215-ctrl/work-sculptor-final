
#include <cmath>
#include <iostream>

#include "sculptor.h"

static const int ESCALA = 2;  // voxels por pixel do Minecraft
static const int MARGEM = 2;  // folga (em voxels) nas bordas da matriz

/** Converte uma coordenada em pixels para voxels. */
static int px(double p) { return MARGEM + (int)std::lround(p * ESCALA); }

static void bloco(Sculptor &s, double x0, double x1, double y0, double y1,
                  double z0, double z1) {
  s.putBox(px(x0), px(x1) - 1, px(y0), px(y1) - 1, px(z0), px(z1) - 1);
}

int main() {
  // Maior extensão do modelo: ~28 px (x), ~16 px (y), ~9 px (z)
  Sculptor s(64, 36, 24);

  // ---------------- Cores ----------------
  const float pelo[3] = {0.87f, 0.86f, 0.84f};        // branco acinzentado
  const float peloEscuro[3] = {0.70f, 0.66f, 0.62f};  // "sela" das costas
  const float focinho[3] = {0.80f, 0.75f, 0.68f};     // bege do focinho
  const float preto[3] = {0.08f, 0.08f, 0.08f};       // nariz e olhos
  const float orelhaInt[3] = {0.45f, 0.35f, 0.30f};   // interior das orelhas
  const float coleira[3] = {0.80f, 0.10f, 0.10f};     // coleira vermelha

  // ---------------- Patas (2 x 8 x 2 px) ----------------
  s.setColor(pelo[0], pelo[1], pelo[2], 1.0f);
  bloco(s, 7, 9, 0, 8, 1.5, 3.5);    // dianteira esquerda
  bloco(s, 7, 9, 0, 8, 4.5, 6.5);    // dianteira direita
  bloco(s, 18, 20, 0, 8, 1.5, 3.5);  // traseira esquerda
  bloco(s, 18, 20, 0, 8, 4.5, 6.5);  // traseira direita

  // ---------------- Corpo (9 x 6 x 6 px) ----------------
  bloco(s, 12, 21, 7, 13, 1, 7);

  // ---------------- Juba / peito (6 x 7 x 8 px) ----------------
  bloco(s, 6, 12, 7, 14, 0, 8);

  // Pelagem mais escura no dorso
  s.setColor(peloEscuro[0], peloEscuro[1], peloEscuro[2], 1.0f);
  bloco(s, 12, 21, 12.5, 13, 1, 7);
  bloco(s, 6.5, 12, 13.5, 14, 0, 8);

  // ---------------- Coleira (anel vermelho em volta do pescoço) ----------------
  s.setColor(coleira[0], coleira[1], coleira[2], 1.0f);
  bloco(s, 7, 8, 6.5, 14.5, -0.5, 8.5);

  // ---------------- Cabeça (4 x 6 x 6 px) ----------------
  s.setColor(pelo[0], pelo[1], pelo[2], 1.0f);
  bloco(s, 3, 7, 7.5, 13.5, 1, 7);

  // ---------------- Orelhas (1 x 2 x 2 px) ----------------
  bloco(s, 5, 6, 13.5, 15.5, 1, 3);
  bloco(s, 5, 6, 13.5, 15.5, 5, 7);
  s.setColor(orelhaInt[0], orelhaInt[1], orelhaInt[2], 1.0f);
  bloco(s, 5, 5.5, 13.5, 15, 1.5, 2.5);  // parte interna (face da frente)
  bloco(s, 5, 5.5, 13.5, 15, 5.5, 6.5);

  // ---------------- Focinho (4 x 3 x 3 px) ----------------
  s.setColor(focinho[0], focinho[1], focinho[2], 1.0f);
  bloco(s, 0, 4, 7.5, 10.5, 2.5, 5.5);

  // Nariz
  s.setColor(preto[0], preto[1], preto[2], 1.0f);
  bloco(s, 0, 1, 9.5, 10.5, 3, 5);

  // ---------------- Olhos ----------------
  bloco(s, 3, 3.5, 10.5, 11.5, 2, 3);
  bloco(s, 3, 3.5, 10.5, 11.5, 5, 6);

  // ---------------- Cauda (2 x 8 x 2 px, inclinada ~45 graus) ----------------
  s.setColor(pelo[0], pelo[1], pelo[2], 1.0f);
  for (int i = 0; i < 12; i++) {
    double x = 21 + i * 0.5;
    double yTopo = 12.5 - i * 0.5;
    bloco(s, x, x + 2, yTopo - 2, yTopo, 3, 5);
  }

  s.writeOFF("cachorro.off");
  std::cout << "Cachorro do Minecraft desenhado. Arquivo gerado: cachorro.off\n";
  return 0;
}
