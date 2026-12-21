/* enemy.h - IA del enemigo "Lurker" (port de enemyFollow). C++ simple, sin Unity. */
#ifndef PZ_ENEMY_H
#define PZ_ENEMY_H
namespace pz {

struct Vec3 { float x, y, z; };

class Enemy {
public:
    /* Constructor: moveSpeed y rotationSpeed valen 3 (los valores con que venia el script original) */
    Enemy();

    /* enemyFollow.Awake: guarda donde esta el enemigo y hacia donde mira */
    void Awake(const Vec3 &position, const Vec3 &forward);

    /* enemyFollow.Start: elige a quien perseguir (en el original: el objeto con la etiqueta "Player").
       Guarda un puntero a la posicion del jugador, que el motor mantiene actualizada. */
    void Start(const Vec3 *targetPosition);

    /* enemyFollow.Update: cada cuadro gira hacia el jugador (interpolacion esferica) y avanza hacia adelante */
    void Update(float dt);

    Vec3 position, forward;       /* forward siempre es un vector unitario */
    float moveSpeed, rotationSpeed;

private:
    const Vec3 *target_;
};

} /* namespace pz */
#endif
