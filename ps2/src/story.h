/* story.h - Historia de Pizza Delivery.
 *
 * Port a C++ simple (sin Unity, sin MonoBehaviour, sin GameObject) de:
 *   MainScript (banderas globales y subtitulo) y los scripts de zonas de evento:
 *   DoorOpenClose, lobbyTrigger, PlacePizza, roomTrigger, upstairMessage, itsFromUpstairsMessage,
 *   cupboardSearch, attendCell, attendPhone, seeEnemy, pizzaPile, loadScene, loadMenu, escape.
 * Los nombres de funciones (Start, Update, OnTriggerEnter...) y de banderas son los del juego original.
 *
 * Las "corrutinas" de Unity (yield WaitForSeconds) se reescribieron como pequenas maquinas de estados con
 * temporizador: Update(dt) las hace avanzar. No usa STL, new, excepciones ni RTTI: apto para PS2SDK.
 *
 * La historia NO sabe como se dibuja un objeto ni como suena un sonido: le avisa al "anfitrion" (StoryHost,
 * una tabla de funciones) con identificadores como OBJ_ELECTRICITY o SND_SHOT. El anfitrion (en la PS2)
 * es quien activa el objeto, reproduce el sonido, etc.
 */
#ifndef PZ_STORY_H
#define PZ_STORY_H

namespace pz {

/* Identificadores de script: DEBEN coincidir con PZ_SCRIPT_* de generated/levelN_colliders.h */
enum ScriptId {
    SCRIPT_NONE = 0,
    SCRIPT_DOOROPENCLOSE = 1,
    SCRIPT_UPSTAIRMESSAGE = 2,
    SCRIPT_SEEENEMY = 3,
    SCRIPT_PLACEPIZZA = 4,
    SCRIPT_LOBBYTRIGGER = 5,
    SCRIPT_CUPBOARDSEARCH = 6,
    SCRIPT_ATTENDPHONE = 7,
    SCRIPT_ITSFROMUPSTAIRSMESSAGE = 8,
    SCRIPT_ATTENDCELL = 9,
    SCRIPT_ROOMTRIGGER = 10,
    SCRIPT_PIZZAPILE = 11,
    SCRIPT_ENEMYFOLLOW = 12,
    SCRIPT_LOADSCENE = 100,   /* pantalla de carga (level0) */
    SCRIPT_LOADMENU = 101     /* pantalla final (level3) */
};

/* Quien entra a la zona: el original comprueba la etiqueta del objeto ("Player" o "Enemy") */
enum Who { WHO_PLAYER = 0, WHO_ENEMY = 1 };

/* Objetos de la escena que la historia enciende/apaga (los GameObject que los scripts originales guardaban) */
enum ObjId {
    OBJ_PIZZA_ON_HAND, OBJ_PIZZA_BOX, OBJ_PIZZA_OPENED, OBJ_CANDLE_WITH_PLAYER, OBJ_CANDLE_ON_TABLE,
    OBJ_ELECTRICITY,     /* las luces de la casa */
    OBJ_CORPSE_OF_MIA, OBJ_MIA_CORPSE, OBJ_CORPSE_OF_MAN,
    OBJ_BLOCK1,          /* bloqueo (de la escalera) que se quita al tomar la vela */
    OBJ_MAIN_DOOR,       /* la puerta principal (animaciones DoorOpen / DoorClose) */
    OBJ_TV_NOISE, OBJ_CELL_PHONE,
    OBJ_MIA_BODY,        /* el Rigidbody de Mia (attendCell.rigidBody): al activarle la gravedad el cuerpo cae */
    OBJ_LURKER, OBJ_JEEP, OBJ_PIZZA_PIECES, OBJ_OPEN_PIZZA,
    OBJ_COUNT            /* cantidad de objetos; levelN_objects.h (generado) usa el MISMO orden */
};

/* Sonidos (los AudioSource que los scripts originales guardaban) */
enum SndId {
    SND_PIZZA_PLACE, SND_SHOT, SND_CANDLE, SND_DING_DONG, SND_DOOR_OPEN, SND_KNOCK, SND_DOOR_SHOT,
    SND_CELL_RING, SND_VIBRATION, SND_DOOR_CLOSE, SND_PHONE_RING, SND_BUILD_UP, SND_PSYCHO, SND_BASS,
    SND_CELL_ANSWER, SND_BODY_FALL, SND_TURN_AROUND
};

/* Funciones que ofrece el motor a la historia. Cada una recibe 'user' (dato libre del anfitrion). */
struct StoryHost {
    void *user;
    void (*setActive)(void *user, int obj, int on);              /* SetActiveRecursively */
    void (*play)(void *user, int snd, int loop);                 /* AudioSource.Play (loop = set_loop) */
    void (*stop)(void *user, int snd);                           /* AudioSource.Stop */
    void (*playAnimation)(void *user, int obj, const char *clip);/* Animation.Play("DoorOpen"/"DoorClose") */
    void (*setGravity)(void *user, int obj, int on);             /* Rigidbody.useGravity */
    void (*setVortex)(void *user, float angleDeg);               /* VortexEffect.angle de la camara */
    void (*loadLevel)(void *user, const char *name);             /* Application.LoadLevel("Scene2") */
};

class Story {
public:
    Story();

    /* MainScript.Start: bloquea el cursor y pone TODAS las banderas de la historia en falso */
    void Start(const StoryHost *host);

    /* Reemplaza al planificador de corrutinas de Unity: hace avanzar las secuencias activas 'dt' segundos */
    void Update(float dt);

    /* OnTriggerEnter / OnTriggerExit de la zona 'script' (ver ScriptId) tocada por 'who' */
    void OnTriggerEnter(int script, int who);
    void OnTriggerExit(int script, int who);

    /* escape.Update: la tecla Esc (en PS2: Start+Select) vuelve al menu */
    void OnEscapePressed();

    /* loadScene.Start / loadMenu.Start: arrancan las pantallas de carga y final */
    void StartLoadScene();
    void StartLoadMenu();

    /* MainScript.OnGUI: texto del subtitulo que hay que dibujar abajo, centrado ("" = nada) */
    const char *Subtitle() const { return subtitle_; }

    /* true si queda alguna secuencia en marcha (util en pruebas) */
    bool Busy() const;

    /* Banderas de MainScript (en el original eran static publicas) */
    bool moveLock, doorShut, pizzaKept, currentGone, shotsHeared, candleTaken, corpseSeen, pizzaOpenedSeen,
         mobileTaken, callEnded, conversationStarted, conversationOver, keySearched, moreShots, guyCorpseSeen,
         tvOn, telephoneRang, telephoneUsed, onGrass, onFloor;

private:
    struct Routine { int script; int variant; int state; float timer; bool active; };
    enum { MAX_ROUTINES = 16, SUBTITLE_MAX = 160 };

    void Say(const char *text);                                  /* MainScript.subtitle = text */
    Routine *StartRoutine(int script, int variant);              /* StartCoroutine: corre hasta el primer yield */
    void Yield(Routine *r, float seconds);                       /* yield WaitForSeconds(seconds) */
    void Line(Routine *r, const char *text, float seconds);      /* subtitulo + espera (patron mas comun) */
    void End(Routine *r);
    void Step(Routine *r);

    void StepPlacePizza(Routine *r);
    void StepDoorOpenClose(Routine *r);
    void StepLobbyTrigger(Routine *r);
    void StepRoomTrigger(Routine *r);
    void StepUpstairMessage(Routine *r);
    void StepItsFromUpstairsMessage(Routine *r);
    void StepCupboardSearch(Routine *r);
    void StepAttendCell(Routine *r);
    void StepAttendPhone(Routine *r);
    void StepLoadScene(Routine *r);
    void StepLoadMenu(Routine *r);

    const StoryHost *host_;
    char subtitle_[SUBTITLE_MAX];
    bool doorAnimate_;       /* DoorOpenClose.doorAnimate: la puerta todavia no sono el timbre */
    Routine routines_[MAX_ROUTINES];
};

} /* namespace pz */
#endif
