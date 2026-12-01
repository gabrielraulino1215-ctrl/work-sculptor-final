#include "sculptor.h"

#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>

Sculptor::Sculptor(int _nx, int _ny, int _nz) {
  nx = (_nx > 0) ? _nx : 1;
  ny = (_ny > 0) ? _ny : 1;
  nz = (_nz > 0) ? _nz : 1;
  r = g = b = 0.0f;
  a = 1.0f;

  // voxels em um bloco contíguo, com ponteiros para planos e linhas
  v = new Voxel**[nx];
  v[0] = new Voxel*[nx * ny];
  v[0][0] = new Voxel[nx * ny * nz];

  for (int i = 0; i < nx; i++) {
    v[i] = v[0] + i * ny;
    for (int j = 0; j < ny; j++) {
      v[i][j] = v[0][0] + (i * ny + j) * nz;
    }
  }

  for (int i = 0; i < nx; i++) {
    for (int j = 0; j < ny; j++) {
      for (int k = 0; k < nz; k++) {
        v[i][j][k].r = 0.0f;
        v[i][j][k].g = 0.0f;
        v[i][j][k].b = 0.0f;
        v[i][j][k].a = 0.0f;
        v[i][j][k].show = false;
      }
    }
  }
}

Sculptor::~Sculptor() {
  delete[] v[0][0];
  delete[] v[0];
  delete[] v;
}

void Sculptor::setColor(float r, float g, float b, float alpha) {
  auto clamp01 = [](float x) { return x < 0.0f ? 0.0f : (x > 1.0f ? 1.0f : x); };
  this->r = clamp01(r);
  this->g = clamp01(g);
  this->b = clamp01(b);
  this->a = clamp01(alpha);
}

void Sculptor::putVoxel(int x, int y, int z) {
  if (x < 0 || x >= nx || y < 0 || y >= ny || z < 0 || z >= nz) return;
  v[x][y][z].show = true;
  v[x][y][z].r = r;
  v[x][y][z].g = g;
  v[x][y][z].b = b;
  v[x][y][z].a = a;
}

void Sculptor::cutVoxel(int x, int y, int z) {
  if (x < 0 || x >= nx || y < 0 || y >= ny || z < 0 || z >= nz) return;
  v[x][y][z].show = false;
}

static void ordena(int &p, int &q) {
  if (p > q) {
    int t = p;
    p = q;
    q = t;
  }
}

void Sculptor::putBox(int x0, int x1, int y0, int y1, int z0, int z1) {
  ordena(x0, x1);
  ordena(y0, y1);
  ordena(z0, z1);
  for (int i = x0; i <= x1; i++)
    for (int j = y0; j <= y1; j++)
      for (int k = z0; k <= z1; k++) putVoxel(i, j, k);
}

void Sculptor::cutBox(int x0, int x1, int y0, int y1, int z0, int z1) {
  ordena(x0, x1);
  ordena(y0, y1);
  ordena(z0, z1);
  for (int i = x0; i <= x1; i++)
    for (int j = y0; j <= y1; j++)
      for (int k = z0; k <= z1; k++) cutVoxel(i, j, k);
}

void Sculptor::putSphere(int xcenter, int ycenter, int zcenter, int radius) {
  if (radius < 0) return;
  for (int i = xcenter - radius; i <= xcenter + radius; i++)
    for (int j = ycenter - radius; j <= ycenter + radius; j++)
      for (int k = zcenter - radius; k <= zcenter + radius; k++) {
        int dx = i - xcenter, dy = j - ycenter, dz = k - zcenter;
        if (dx * dx + dy * dy + dz * dz <= radius * radius) putVoxel(i, j, k);
      }
}

void Sculptor::cutSphere(int xcenter, int ycenter, int zcenter, int radius) {
  if (radius < 0) return;
  for (int i = xcenter - radius; i <= xcenter + radius; i++)
    for (int j = ycenter - radius; j <= ycenter + radius; j++)
      for (int k = zcenter - radius; k <= zcenter + radius; k++) {
        int dx = i - xcenter, dy = j - ycenter, dz = k - zcenter;
        if (dx * dx + dy * dy + dz * dz <= radius * radius) cutVoxel(i, j, k);
      }
}

static bool dentroElipsoide(int dx, int dy, int dz, int rx, int ry, int rz) {
  if ((rx == 0 && dx != 0) || (ry == 0 && dy != 0) || (rz == 0 && dz != 0))
    return false;
  double sx = rx ? (double)dx / rx : 0.0;
  double sy = ry ? (double)dy / ry : 0.0;
  double sz = rz ? (double)dz / rz : 0.0;
  return sx * sx + sy * sy + sz * sz <= 1.0;
}

void Sculptor::putEllipsoid(int xcenter, int ycenter, int zcenter, int rx,
                            int ry, int rz) {
  rx = std::abs(rx);
  ry = std::abs(ry);
  rz = std::abs(rz);
  for (int i = xcenter - rx; i <= xcenter + rx; i++)
    for (int j = ycenter - ry; j <= ycenter + ry; j++)
      for (int k = zcenter - rz; k <= zcenter + rz; k++)
        if (dentroElipsoide(i - xcenter, j - ycenter, k - zcenter, rx, ry, rz))
          putVoxel(i, j, k);
}

void Sculptor::cutEllipsoid(int xcenter, int ycenter, int zcenter, int rx,
                            int ry, int rz) {
  rx = std::abs(rx);
  ry = std::abs(ry);
  rz = std::abs(rz);
  for (int i = xcenter - rx; i <= xcenter + rx; i++)
    for (int j = ycenter - ry; j <= ycenter + ry; j++)
      for (int k = zcenter - rz; k <= zcenter + rz; k++)
        if (dentroElipsoide(i - xcenter, j - ycenter, k - zcenter, rx, ry, rz))
          cutVoxel(i, j, k);
}

void Sculptor::writeOFF(const char* filename) {
  std::ofstream fout;
  int nvertices = 0, nfaces = 0, nvoxels = 0;
  fout.open(filename);

  if (!fout.is_open()) {
    std::cerr << "Erro: nao foi possivel abrir \"" << filename << "\"\n";
    exit(1);
  }

  for (int i = 0; i < nx; i++)
    for (int j = 0; j < ny; j++)
      for (int k = 0; k < nz; k++)
        if (v[i][j][k].show) nvoxels++;

  nvertices = 8 * nvoxels;
  nfaces = 6 * nvoxels;

  fout << "OFF\n";
  fout << nvertices << " " << nfaces << " 0\n";

  fout << std::fixed << std::setprecision(1);
  for (int i = 0; i < nx; i++)
    for (int j = 0; j < ny; j++)
      for (int k = 0; k < nz; k++)
        if (v[i][j][k].show) {
          fout << i - 0.5 << " " << j + 0.5 << " " << k - 0.5 << "\n"
               << i - 0.5 << " " << j - 0.5 << " " << k - 0.5 << "\n"
               << i + 0.5 << " " << j - 0.5 << " " << k - 0.5 << "\n"
               << i + 0.5 << " " << j + 0.5 << " " << k - 0.5 << "\n"
               << i - 0.5 << " " << j + 0.5 << " " << k + 0.5 << "\n"
               << i - 0.5 << " " << j - 0.5 << " " << k + 0.5 << "\n"
               << i + 0.5 << " " << j - 0.5 << " " << k + 0.5 << "\n"
               << i + 0.5 << " " << j + 0.5 << " " << k + 0.5 << "\n";
        }

  fout << std::setprecision(2);
  int base = 0;
  for (int i = 0; i < nx; i++)
    for (int j = 0; j < ny; j++)
      for (int k = 0; k < nz; k++)
        if (v[i][j][k].show) {
          const Voxel &vx = v[i][j][k];
          auto face = [&](int a, int b, int c, int d) {
            fout << "4 " << base + a << " " << base + b << " " << base + c
                 << " " << base + d << " " << vx.r << " " << vx.g << " "
                 << vx.b << " " << vx.a << "\n";
          };
          face(0, 3, 2, 1);
          face(4, 5, 6, 7);
          face(0, 1, 5, 4);
          face(0, 4, 7, 3);
          face(3, 7, 6, 2);
          face(1, 2, 6, 5);
          base += 8;
        }

  fout.close();
}
