/* enemy.cpp - IA del enemigo "Lurker" (port de enemyFollow). */
#include "enemy.h"
#include <math.h>

namespace pz {

static float Dot(const Vec3 &a, const Vec3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static Vec3 Normalize(const Vec3 &v, const Vec3 &fallback)
{
    float l = sqrtf(Dot(v, v));
    if (l < 1e-6f) return fallback;
    Vec3 r = { v.x / l, v.y / l, v.z / l };
    return r;
}

/* ----------------------------------------------------------------------------------------------------------
 * SlerpDirection - interpolacion esferica entre dos direcciones unitarias: devuelve la direccion que esta una
 * fraccion 't' (0..1) del camino de 'a' hacia 'b' sobre la esfera. Es lo que hace Quaternion.Slerp con la
 * orientacion del enemigo, vista solo como "hacia donde mira".
 * ---------------------------------------------------------------------------------------------------------- */
static Vec3 SlerpDirection(const Vec3 &a, const Vec3 &b, float t)
{
    float d = Dot(a, b);
    if (d > 1.0f) d = 1.0f;
    if (d < -1.0f) d = -1.0f;
    float theta = acosf(d);
    if (theta < 1e-4f) return b;
    if (theta > 3.14159f - 1e-3f) {            /* direcciones opuestas: girar por un lado cualquiera (el horizontal) */
        Vec3 side = { -a.z, 0.0f, a.x };
        Vec3 up = Normalize(side, Vec3());
        float c = cosf(3.14159265f * t), s = sinf(3.14159265f * t);
        Vec3 r = { a.x * c + up.x * s, a.y * c + up.y * s, a.z * c + up.z * s };
        return r;
    }
    float sa = sinf((1.0f - t) * theta) / sinf(theta), sb = sinf(t * theta) / sinf(theta);
    Vec3 r = { a.x * sa + b.x * sb, a.y * sa + b.y * sb, a.z * sa + b.z * sb };
    return r;
}

/* Enemy::Enemy - valores del script original: moveSpeed = 3, rotationSpeed = 3. */
Enemy::Enemy() : moveSpeed(3.0f), rotationSpeed(3.0f), target_(0)
{
    position.x = position.y = position.z = 0.0f;
    forward.x = 0.0f; forward.y = 0.0f; forward.z = 1.0f;
}

/* Enemy::Awake - enemyFollow.Awake: "myTransform = transform": recuerda su posicion y su direccion. */
void Enemy::Awake(const Vec3 &p, const Vec3 &f)
{
    position = p;
    Vec3 fb = { 0.0f, 0.0f, 1.0f };
    forward = Normalize(f, fb);
}

/* Enemy::Start - enemyFollow.Start: "target = GameObject.FindWithTag('Player').transform". */
void Enemy::Start(const Vec3 *targetPosition) { target_ = targetPosition; }

/* ----------------------------------------------------------------------------------------------------------
 * Enemy::Update - enemyFollow.Update. Cada cuadro:
 *   1) mira hacia el jugador girando de a poco (fraccion rotationSpeed * dt del giro que le falta; Unity
 *      limita esa fraccion a 1);
 *   2) avanza en la direccion en que mira: posicion += forward * moveSpeed * dt.
 * Como gira con "tiempo de reaccion", el enemigo da vueltas anchas si el jugador se mueve rapido.
 * ---------------------------------------------------------------------------------------------------------- */
void Enemy::Update(float dt)
{
    if (!target_) return;
    Vec3 to = { target_->x - position.x, target_->y - position.y, target_->z - position.z };
    Vec3 want = Normalize(to, forward);
    float t = rotationSpeed * dt;
    if (t > 1.0f) t = 1.0f;
    if (t < 0.0f) t = 0.0f;
    forward = Normalize(SlerpDirection(forward, want, t), forward);
    position.x += forward.x * moveSpeed * dt;
    position.y += forward.y * moveSpeed * dt;
    position.z += forward.z * moveSpeed * dt;
}

} /* namespace pz */
