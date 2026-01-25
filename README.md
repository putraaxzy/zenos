# Zeno's Paradox

Visualisasi paradoks Zeno pake OpenGL. Konsepnya diambil dari jurus Infinity nya Gojo di JJK - dimana makin deket ke target, makin lambat geraknya sampe ga pernah nyampe.

## Apa sih ini ?

Jadi ada cube (projectile) yang terbang ke arah sphere (Gojo). Kalo infinity nyala, si cube cuma bisa maju 5% dari sisa jarak tiap frame-nya. Jadinya makin lama makin lambat, secara teori ga bakal pernah nyentuh.

Kalo infinity mati ya nabrak biasa aja.

Ini basically visualisasi dari paradoks matematika klasik - kalo mau jalan dari A ke B, harus lewatin setengah jarak dulu, terus setengahnya lagi, terus setengahnya lagi... sampe infinity. Tapi kenyataannya limit-nya tetep ada (converge).

## Build

```bash
# install dulu (linux)
sudo apt install freeglut3-dev libgl1-mesa-dev cmake

# compile
mkdir build && cd build
cmake .. && make

# jalanin
./zenos
```

## Kontrol

- **Spasi** - nyalain/matiin infinity
- **R** - reset ulang posisi cube
- **Scroll** - zoom in/out
- **Drag kiri** - muter kamera keliling
- **Drag kanan** - geser kamera
- **Arrow keys** - geser kamera juga
- **ESC** - cabut

## Struktur Project

```
zenos/
├── CMakeLists.txt        # config cmake
├── include/
│   ├── physics.h         # struct GameState, class Physics
│   └── renderer.h        # class Renderer, state kamera
└── src/
    ├── main.cpp          # setup GLUT, callbacks input
    ├── physics.cpp       # update posisi, math zeno
    └── renderer.cpp      # render OpenGL, texture, HUD
```

## Penjelasan Tiap File

### GameState (physics.h)

Nyimpen semua data simulasi:
- `gojoZ`, `objectZ` - posisi di sumbu Z
- `isInfinityActive` - barrier nyala apa engga
- `isImpact` - udah nabrak belum
- `zenoSteps` - udah berapa kali iterasi
- `totalTraveled` - total jarak yg udah ditempuh
- `currentVelocity` - kecepatan frame ini

### Physics::update (physics.cpp)

Inti logikanya:

```cpp
// kalo infinity nyala
if (isInfinityActive) {
    gap = jarak_sekarang - safe_distance;
    velocity = gap * 0.05;  // maju 5% dari sisa
    objectZ -= velocity;
}
// kalo mati
else {
    velocity = 0.2;  // konstan
    objectZ -= velocity;
    // cek nabrak
}
```

Safe distance = 3.1 (radius barrier 2.5 + radius object 0.6). Jadi cube berhenti sebelum masuk barrier.

### Renderer (renderer.cpp)

Pake OpenGL fixed-function (bukan shader modern). Ada beberapa bagian:

**Texture Generation**
- Gojo: sphere biru + wave pattern, keliatan kayak energy
- Barrier: ripple effect, transparan
- Projectile: texture lava, oranye kemerahan

Semua texture 256x256, di-generate pas init pake math (sin, cos, noise).

**Camera**
- Spherical coordinates: distance, angleX, angleY
- Bisa rotate (drag kiri), pan (drag kanan), zoom (scroll)
- Default view: jarak 20, sudut 30° x 45°

**Render Order**
1. Grid lantai
2. Gojo body (opaque, render duluan)
3. Projectile cube (opaque)
4. Barrier sphere (transparan, render terakhir biar blend bener)
5. HUD 2D di atas semuanya

**Transparan Trick**
Barrier pake `glDepthMask(GL_FALSE)` biar ga nulis ke depth buffer. Jadi object di belakangnya tetep keliatan tembus.

### main.cpp

Setup standar GLUT:
- Bikin window 1024x768
- Register callback (display, resize, keyboard, mouse)
- Timer 16ms buat ~60 FPS
- Main loop

## HUD Info

Pas jalan, di kiri bawah ada info:
- Status infinity (aktif/non-aktif, warna ijo/abu)
- Jarak total ke gojo
- Sisa jarak ke barrier (converge ke 0)
- Velocity sekarang (makin kecil)
- Jumlah steps/iterasi

Kalo infinity mati dan nabrak, muncul "IMPACT DETECTED" warna merah.

## Angka-angka

| Apa | Nilai |
|-----|-------|
| Posisi awal cube | z = 15 |
| Posisi gojo | z = 0 |
| Radius barrier | 2.5 |
| Radius object | 0.6 |
| Safe distance | 3.1 |
| Zeno fraction | 5% |
| Normal velocity | 0.2/frame |
| Texture size | 256x256 |
| Target FPS | 60 |

## Dependencies

- OpenGL
- GLUT (freeglut di linux)
- CMake 3.10+
- Compiler C++17

---

Buat tugas/belajar OpenGL + matematika.
