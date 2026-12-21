/* story.cpp - Historia de Pizza Delivery (ver story.h).
 * Cada funcion lleva un comentario en espanol que explica QUE hace; los textos de los dialogos, las esperas en
 * segundos y el orden de las acciones salen del codigo original (Assembly-UnityScript.dll). */
#include "story.h"
#include <string.h>

namespace pz {

/* ----------------------------------------------------------------------------------------------------------
 * Story::Story - constructor. Deja todo en reposo. Ademas, DoorOpenClose.doorAnimate arranca en verdadero
 * (el original lo ponia en true en el constructor del script): significa "el timbre aun no sono".
 * ---------------------------------------------------------------------------------------------------------- */
Story::Story() : host_(0), doorAnimate_(true)
{
    memset(routines_, 0, sizeof(routines_));
    subtitle_[0] = '\0';
    moveLock = doorShut = pizzaKept = currentGone = shotsHeared = candleTaken = corpseSeen = pizzaOpenedSeen = false;
    mobileTaken = callEnded = conversationStarted = conversationOver = keySearched = moreShots = false;
    guyCorpseSeen = tvOn = telephoneRang = telephoneUsed = onGrass = onFloor = false;
}

/* ----------------------------------------------------------------------------------------------------------
 * Story::Start - MainScript.Start. Al empezar el nivel: (el original ademas bloquea el cursor del raton, cosa
 * que en la PS2 no aplica) y pone TODAS las banderas de la historia en falso, vacia el subtitulo y detiene
 * cualquier secuencia anterior. 'host' son las funciones del motor que la historia podra llamar.
 * ---------------------------------------------------------------------------------------------------------- */
void Story::Start(const StoryHost *host)
{
    host_ = host;
    memset(routines_, 0, sizeof(routines_));
    subtitle_[0] = '\0';
    doorAnimate_ = true;
    moveLock = doorShut = pizzaKept = currentGone = shotsHeared = candleTaken = corpseSeen = pizzaOpenedSeen = false;
    mobileTaken = callEnded = conversationStarted = conversationOver = keySearched = moreShots = false;
    guyCorpseSeen = tvOn = telephoneRang = telephoneUsed = onGrass = onFloor = false;
}

/* Story::Say - equivale a "MainScript.subtitle = texto". El texto se dibuja abajo de la pantalla (OnGUI). */
void Story::Say(const char *text)
{
    strncpy(subtitle_, text, SUBTITLE_MAX - 1);
    subtitle_[SUBTITLE_MAX - 1] = '\0';
}

/* Story::Busy - indica si hay alguna secuencia (corrutina) en marcha. */
bool Story::Busy() const
{
    for (int i = 0; i < MAX_ROUTINES; i++) if (routines_[i].active) return true;
    return false;
}

/* ----------------------------------------------------------------------------------------------------------
 * Story::StartRoutine - equivale a StartCoroutine: reserva un hueco, y ejecuta la secuencia de inmediato hasta su
 * primer "yield" (asi lo hace Unity). Devuelve el hueco, o 0 si ya hay demasiadas secuencias a la vez.
 * ---------------------------------------------------------------------------------------------------------- */
Story::Routine *Story::StartRoutine(int script, int variant)
{
    for (int i = 0; i < MAX_ROUTINES; i++) {
        Routine *r = &routines_[i];
        if (r->active) continue;
        r->script = script; r->variant = variant; r->state = 0; r->timer = 0.0f; r->active = true;
        Step(r);
        return r;
    }
    return 0;
}

/* Story::Yield - "yield return new WaitForSeconds(seconds)": la secuencia se duerme y, al despertar, ejecuta el
 * siguiente estado (state + 1). */
void Story::Yield(Routine *r, float seconds) { r->timer = seconds; r->state++; }

/* Story::Line - patron muy usado: muestra una linea de dialogo y espera 'seconds' antes de seguir. */
void Story::Line(Routine *r, const char *text, float seconds) { Say(text); Yield(r, seconds); }

/* Story::End - la secuencia terminó (equivale a salir del metodo / "yield break"). */
void Story::End(Routine *r) { r->active = false; }

/* ----------------------------------------------------------------------------------------------------------
 * Story::Update - reemplaza al planificador de corrutinas de Unity. Resta 'dt' segundos a cada secuencia
 * dormida y, cuando se cumple la espera, ejecuta su siguiente estado. Hay que llamarla una vez por cuadro.
 * ---------------------------------------------------------------------------------------------------------- */
void Story::Update(float dt)
{
    for (int i = 0; i < MAX_ROUTINES; i++) {
        Routine *r = &routines_[i];
        if (!r->active) continue;
        r->timer -= dt;
        if (r->timer <= 0.0f) Step(r);
    }
}

/* Story::Step - ejecuta el estado actual de una secuencia (elige a que script pertenece). */
void Story::Step(Routine *r)
{
    switch (r->script) {
    case SCRIPT_PLACEPIZZA:             StepPlacePizza(r); break;
    case SCRIPT_DOOROPENCLOSE:          StepDoorOpenClose(r); break;
    case SCRIPT_LOBBYTRIGGER:           StepLobbyTrigger(r); break;
    case SCRIPT_ROOMTRIGGER:            StepRoomTrigger(r); break;
    case SCRIPT_UPSTAIRMESSAGE:         StepUpstairMessage(r); break;
    case SCRIPT_ITSFROMUPSTAIRSMESSAGE: StepItsFromUpstairsMessage(r); break;
    case SCRIPT_CUPBOARDSEARCH:         StepCupboardSearch(r); break;
    case SCRIPT_ATTENDCELL:             StepAttendCell(r); break;
    case SCRIPT_ATTENDPHONE:            StepAttendPhone(r); break;
    case SCRIPT_LOADSCENE:              StepLoadScene(r); break;
    case SCRIPT_LOADMENU:               StepLoadMenu(r); break;
    default: End(r); break;
    }
}

/* ----------------------------------------------------------------------------------------------------------
 * Story::OnTriggerEnter - el jugador (o el enemigo) entro a una zona de evento. Segun la zona y las banderas de
 * la historia, arranca la secuencia que corresponde. Las condiciones son las de los scripts originales, en el
 * mismo orden (if / else if).
 * ---------------------------------------------------------------------------------------------------------- */
void Story::OnTriggerEnter(int script, int who)
{
    switch (script) {

    /* PlacePizza.OnTriggerEnter: la mesa donde se deja la pizza */
    case SCRIPT_PLACEPIZZA:
        if (who != WHO_PLAYER) break;
        if (doorShut && !pizzaKept) StartRoutine(SCRIPT_PLACEPIZZA, 0);          /* dejar la pizza: empieza el horror */
        else if (shotsHeared && !candleTaken) StartRoutine(SCRIPT_PLACEPIZZA, 1);/* tomar la vela */
        break;

    /* DoorOpenClose.OnTriggerEnter: la puerta principal */
    case SCRIPT_DOOROPENCLOSE:
        if (who != WHO_PLAYER) break;
        if (doorAnimate_) { doorAnimate_ = false; StartRoutine(SCRIPT_DOOROPENCLOSE, 0); }        /* timbre y dialogo de entrada */
        else if (callEnded && !conversationStarted) { conversationStarted = true; StartRoutine(SCRIPT_DOOROPENCLOSE, 1); } /* charla con el hombre de afuera */
        else if (keySearched && !moreShots) { moreShots = true; StartRoutine(SCRIPT_DOOROPENCLOSE, 2); }                   /* "no hay llave" y mas disparos */
        else if (shotsHeared && !candleTaken) StartRoutine(SCRIPT_DOOROPENCLOSE, 3);              /* "(Its too dark...)" */
        break;

    /* lobbyTrigger.OnTriggerEnter: el vestibulo, justo despues de la puerta */
    case SCRIPT_LOBBYTRIGGER:
        if (who != WHO_PLAYER) break;
        if (corpseSeen && !pizzaOpenedSeen) StartRoutine(SCRIPT_LOBBYTRIGGER, 0);        /* la pizza abierta; suena el celular */
        else if (!doorShut) StartRoutine(SCRIPT_LOBBYTRIGGER, 1);                        /* se cierra la puerta detras */
        else if (guyCorpseSeen && !tvOn) StartRoutine(SCRIPT_LOBBYTRIGGER, 2);           /* se enciende la tele; luego suena el telefono */
        else if (!pizzaKept) StartRoutine(SCRIPT_LOBBYTRIGGER, 3);                       /* recordatorio de dejar la pizza */
        break;

    /* roomTrigger.OnTriggerEnter: la habitacion de arriba */
    case SCRIPT_ROOMTRIGGER:
        if (who != WHO_PLAYER) break;
        if (!corpseSeen) StartRoutine(SCRIPT_ROOMTRIGGER, 0);
        else if (moreShots && !guyCorpseSeen) StartRoutine(SCRIPT_ROOMTRIGGER, 1);
        else if (conversationStarted && !keySearched) StartRoutine(SCRIPT_ROOMTRIGGER, 2);
        break;

    /* upstairMessage.OnTriggerEnter: la escalera */
    case SCRIPT_UPSTAIRMESSAGE:
        if (who == WHO_PLAYER && !currentGone) StartRoutine(SCRIPT_UPSTAIRMESSAGE, 0);
        break;

    /* itsFromUpstairsMessage.OnTriggerEnter: zona 'itsFromUpstairs' mientras suena el celular */
    case SCRIPT_ITSFROMUPSTAIRSMESSAGE:
        if (who == WHO_PLAYER && pizzaOpenedSeen && !mobileTaken) StartRoutine(SCRIPT_ITSFROMUPSTAIRSMESSAGE, 0);
        break;

    /* cupboardSearch.OnTriggerEnter: el estante donde se busca la llave */
    case SCRIPT_CUPBOARDSEARCH:
        if (who == WHO_PLAYER && conversationOver && !keySearched) StartRoutine(SCRIPT_CUPBOARDSEARCH, 0);
        break;

    /* attendCell.OnTriggerEnter: el celular que vibra */
    case SCRIPT_ATTENDCELL:
        if (who == WHO_PLAYER && pizzaOpenedSeen && !mobileTaken) { mobileTaken = true; StartRoutine(SCRIPT_ATTENDCELL, 0); }
        break;

    /* attendPhone.OnTriggerEnter: el telefono fijo; despues pasa a la persecucion (Scene2) */
    case SCRIPT_ATTENDPHONE:
        if (who == WHO_PLAYER && telephoneRang && !telephoneUsed) { telephoneUsed = true; StartRoutine(SCRIPT_ATTENDPHONE, 0); }
        break;

    /* seeEnemy.OnTriggerEnter: el enemigo entra al campo de vision de la camara -> efecto de torbellino */
    case SCRIPT_SEEENEMY:
        if (who == WHO_ENEMY && host_ && host_->setVortex) host_->setVortex(host_->user, 220.0f);
        break;

    /* pizzaPile.OnTriggerEnter: llegar a la pila de pizzas termina la persecucion -> Scene3 (el final) */
    case SCRIPT_PIZZAPILE:
        if (who == WHO_PLAYER && host_ && host_->loadLevel) host_->loadLevel(host_->user, "Scene3");
        break;

    default: break;
    }
}

/* Story::OnTriggerExit - seeEnemy.OnTriggerExit: el enemigo sale de la vista -> se quita el torbellino. */
void Story::OnTriggerExit(int script, int who)
{
    if (script == SCRIPT_SEEENEMY && who == WHO_ENEMY && host_ && host_->setVortex) host_->setVortex(host_->user, 0.0f);
}

/* Story::OnEscapePressed - escape.Update: al pulsar Esc se carga la escena "Menu". */
void Story::OnEscapePressed() { if (host_ && host_->loadLevel) host_->loadLevel(host_->user, "Menu"); }

/* Story::StartLoadScene - loadScene.Start (level0, pantalla de carga): espera 4 s y carga "Scene1". */
void Story::StartLoadScene() { StartRoutine(SCRIPT_LOADSCENE, 0); }
/* Story::StartLoadMenu - loadMenu.Start (level3, final): espera, hace un fundido y vuelve al "Menu". */
void Story::StartLoadMenu() { StartRoutine(SCRIPT_LOADMENU, 0); }

/* ==========================================================================================================
 * SECUENCIAS (las corrutinas del original, estado por estado)
 * ========================================================================================================== */

/* ----------------------------------------------------------------------------------------------------------
 * Story::StepPlacePizza - PlacePizza.OnTriggerEnter.
 * variante 0 (dejar la pizza): quita la pizza de la mano y pone la caja en la mesa (con sonido); 10 s despues se
 *   corta la luz; 10 s despues aparece el cuerpo de Mia y suena un disparo; 5 s despues una voz grita "Mam!..." y
 *   la bandera shotsHeared queda activa; 5 s despues se borra el subtitulo.
 * variante 1 (tomar la vela): la vela de la mesa pasa a la mano, se quita el bloqueo de la escalera y suena.
 * ---------------------------------------------------------------------------------------------------------- */
void Story::StepPlacePizza(Routine *r)
{
    if (r->variant == 1) {
        Say("");
        host_->setActive(host_->user, OBJ_CANDLE_ON_TABLE, 0);
        host_->setActive(host_->user, OBJ_CANDLE_WITH_PLAYER, 1);
        candleTaken = true;
        host_->setActive(host_->user, OBJ_BLOCK1, 0);
        host_->play(host_->user, SND_CANDLE, 0);
        End(r);
        return;
    }
    switch (r->state) {
    case 0:
        Say("");
        host_->setActive(host_->user, OBJ_PIZZA_ON_HAND, 0);
        host_->setActive(host_->user, OBJ_PIZZA_BOX, 1);
        host_->play(host_->user, SND_PIZZA_PLACE, 0);
        pizzaKept = true;
        Yield(r, 10.0f); break;
    case 1:
        host_->setActive(host_->user, OBJ_ELECTRICITY, 0);          /* se corta la luz */
        currentGone = true;
        Yield(r, 10.0f); break;
    case 2:
        host_->setActive(host_->user, OBJ_CORPSE_OF_MIA, 1);
        host_->play(host_->user, SND_SHOT, 0);
        Yield(r, 5.0f); break;
    case 3:
        Say("Mam! Is everything OK up there!?");
        shotsHeared = true;
        Yield(r, 5.0f); break;
    default:
        Say(""); End(r); break;
    }
}

/* ----------------------------------------------------------------------------------------------------------
 * Story::StepDoorOpenClose - DoorOpenClose.OnTriggerEnter (la puerta principal).
 * variante 0: suena el timbre; tras 5 s hay un dialogo ("Who is it?" / "Pizza delivery!" / "...Come on in...") y la
 *   puerta se abre con su animacion y sonido.
 * variante 1: (tras la llamada del celular) charla de la puerta con el hombre de afuera; al final dice que hay
 *   una llave arriba en el estante (conversationOver = true).
 * variante 2: (tras buscar en el estante) el hombre dice que no hay llave, se queda callado y se oye un disparo
 *   con su cuerpo apareciendo.
 * variante 3: solo muestra "(Its too dark...)".
 * ---------------------------------------------------------------------------------------------------------- */
void Story::StepDoorOpenClose(Routine *r)
{
    switch (r->variant) {
    case 0:
        switch (r->state) {
        case 0: host_->play(host_->user, SND_DING_DONG, 0); Yield(r, 5.0f); break;
        case 1: Line(r, ">Who is it?", 2.0f); break;
        case 2: Line(r, "Pizza delivery!", 2.0f); break;
        case 3: Line(r, ">Oh! Could you please wait inside? I will get the money from upstairs. Come on in...", 4.0f); break;
        default:
            Say("");
            host_->playAnimation(host_->user, OBJ_MAIN_DOOR, "DoorOpen");
            host_->play(host_->user, SND_DOOR_OPEN, 0);
            End(r); break;
        }
        break;
    case 1:
        switch (r->state) {
        case 0:
            host_->setActive(host_->user, OBJ_MIA_CORPSE, 0);
            host_->play(host_->user, SND_KNOCK, 0);
            Line(r, ">Who is this?", 2.0f); break;
        case 1:  Line(r, "I'm a delivery boy. Please let me out!!!", 2.0f); break;
        case 2:  Line(r, ">Where is Annie?", 4.0f); break;
        case 3:  Line(r, "She.. She is dead!", 2.0f); break;
        case 4:  Line(r, ">WHAT?", 2.0f); break;
        case 5:  Line(r, "Her body.. is.. floating..", 2.0f); break;
        case 6:  Line(r, ">What are you? nuts?? I'm calling the cops!", 3.0f); break;
        case 7:  Line(r, "Sir.. please listen..", 2.0f); break;
        case 8:  Line(r, ">Open this door!", 2.0f); break;
        case 9:  Line(r, "I can't! Its locked!", 2.0f); break;
        case 10: Line(r, ">You are in a lot of trouble...", 2.0f); break;
        case 11: Line(r, "LISTEN TO ME YOU ASS!!!! I WANT TO GET THE FUCK OUT OF HERE AND I DON'T KNOW WHAT'S GOING ON", 5.0f); break;
        case 12: Line(r, "...", 2.0f); break;
        case 13: conversationOver = true; Line(r, ">OK. There will be a key upstairs, on the shelves. Go get it.", 7.0f); break;
        default: Say(""); End(r); break;
        }
        break;
    case 2:
        switch (r->state) {
        case 0: Line(r, "Hey! There is no key there!?", 4.0f); break;
        case 1: Line(r, "", 3.0f); break;
        case 2: Line(r, "Hey! Are you there?", 4.0f); break;
        case 3: Line(r, "", 6.0f); break;
        default:
            host_->setActive(host_->user, OBJ_CORPSE_OF_MAN, 1);
            host_->play(host_->user, SND_DOOR_SHOT, 0);
            End(r); break;
        }
        break;
    default:
        Say("(Its too dark...)"); End(r); break;
    }
}

/* ----------------------------------------------------------------------------------------------------------
 * Story::StepLobbyTrigger - lobbyTrigger.OnTriggerEnter (el vestibulo).
 * variante 0: ve la pizza abierta ("(THE... PIZZA...!?\?\?)"); 5 s despues empiezan a sonar en bucle el tono de
 *   llamada y la vibracion del celular.
 * variante 1: la puerta principal se cierra detras (animacion DoorClose y sonido) y un recordatorio dice que hay
 *   que dejar la pizza en la mesa.
 * variante 2: se enciende la tele con ruido; 15 s despues suena el telefono fijo (telephoneRang = true).
 * variante 3: solo el recordatorio "(Better place the pizza on the table)".
 * ---------------------------------------------------------------------------------------------------------- */
void Story::StepLobbyTrigger(Routine *r)
{
    switch (r->variant) {
    case 0:
        if (r->state == 0) { pizzaOpenedSeen = true; Line(r, "(THE... PIZZA...!?\?\?)", 5.0f); }
        else {
            Say("");
            host_->play(host_->user, SND_CELL_RING, 1);    /* en bucle */
            host_->play(host_->user, SND_VIBRATION, 1);    /* en bucle */
            End(r);
        }
        break;
    case 1:
        if (r->state == 0) {
            doorShut = true;
            host_->playAnimation(host_->user, OBJ_MAIN_DOOR, "DoorClose");
            Line(r, "(Better place the pizza on the table)", 2.0f);
        } else { host_->play(host_->user, SND_DOOR_CLOSE, 0); End(r); }
        break;
    case 2:
        if (r->state == 0) { tvOn = true; host_->setActive(host_->user, OBJ_TV_NOISE, 1); Yield(r, 15.0f); }
        else { host_->play(host_->user, SND_PHONE_RING, 0); telephoneRang = true; End(r); }
        break;
    default:
        Say("(Better place the pizza on the table)"); End(r); break;
    }
}

/* ----------------------------------------------------------------------------------------------------------
 * Story::StepRoomTrigger - roomTrigger.OnTriggerEnter (la habitacion de arriba).
 * variante 0: primera vez: la pizza aparece abierta (la caja se oculta) y suena una musica de tension; 4 s despues
 *   grita "HOLY... I GOTTA GET THE FUCK OUT OF HERE!!!" y 7 s despues se borra el subtitulo.
 * variante 1: se ve el cuerpo del hombre (guyCorpseSeen) y suena un sonido psicotico.
 * variante 2: suena un bajo profundo (la tension sube tras empezar la charla).
 * ---------------------------------------------------------------------------------------------------------- */
void Story::StepRoomTrigger(Routine *r)
{
    switch (r->variant) {
    case 0:
        switch (r->state) {
        case 0:
            host_->setActive(host_->user, OBJ_PIZZA_OPENED, 1);
            host_->setActive(host_->user, OBJ_PIZZA_BOX, 0);
            corpseSeen = true;
            host_->play(host_->user, SND_BUILD_UP, 0);
            Yield(r, 4.0f); break;
        case 1: Line(r, "HOLY... I GOTTA GET THE FUCK OUT OF HERE!!!", 7.0f); break;
        default: Say(""); End(r); break;
        }
        break;
    case 1:
        guyCorpseSeen = true; host_->play(host_->user, SND_PSYCHO, 0); End(r); break;
    default:
        host_->play(host_->user, SND_BASS, 0); End(r); break;
    }
}

/* Story::StepUpstairMessage - upstairMessage.OnTriggerEnter: si aun hay luz, el protagonista piensa
 * "(I shouldn't sneak in!)" durante 2 s y se borra. */
void Story::StepUpstairMessage(Routine *r)
{
    if (r->state == 0) Line(r, "(I shouldn't sneak in!)", 2.0f);
    else { Say(""); End(r); }
}

/* Story::StepItsFromUpstairsMessage - itsFromUpstairsMessage.OnTriggerEnter: mientras suena el celular y aun no
 * lo tomaste (zona 'itsFromUpstairs'), piensa "(Its from upstairs!)" durante 3 s. */
void Story::StepItsFromUpstairsMessage(Routine *r)
{
    if (r->state == 0) Line(r, "(Its from upstairs!)", 3.0f);
    else { Say(""); End(r); }
}

/* ----------------------------------------------------------------------------------------------------------
 * Story::StepCupboardSearch - cupboardSearch.OnTriggerEnter (el estante). Se busca la llave: se apaga el objeto
 * 'jeep' (el mismo que aparece al terminar la llamada del celular), aparecen los trozos de pizza y se oculta la
 * pizza abierta; 5 s despues dice "(There is no key in here!)" y 7 s despues se borra el subtitulo.
 * ---------------------------------------------------------------------------------------------------------- */
void Story::StepCupboardSearch(Routine *r)
{
    switch (r->state) {
    case 0:
        host_->setActive(host_->user, OBJ_JEEP, 0);
        keySearched = true;
        host_->setActive(host_->user, OBJ_PIZZA_PIECES, 1);
        host_->setActive(host_->user, OBJ_OPEN_PIZZA, 0);
        Yield(r, 5.0f); break;
    case 1: Line(r, "(There is no key in here!)", 7.0f); break;
    default: Say(""); End(r); break;
    }
}

/* ----------------------------------------------------------------------------------------------------------
 * Story::StepAttendCell - attendCell.OnTriggerEnter (el celular). Al agarrarlo: se detienen el tono y la
 * vibracion, el celular desaparece de la mesa y el cuerpo de Mia (colgado de la pared arriba) se suelta y cae
 * (se le activa la gravedad) con un sonido de golpe; 5 s despues se contesta la llamada con
 * un dialogo largo entre el protagonista y un hombre ("Annie?"); al terminar se enciende el objeto 'jeep' y
 * callEnded = true (eso habilita el dialogo en la puerta principal).
 * ---------------------------------------------------------------------------------------------------------- */
void Story::StepAttendCell(Routine *r)
{
    switch (r->state) {
    case 0:
        host_->stop(host_->user, SND_CELL_RING);
        host_->stop(host_->user, SND_VIBRATION);
        host_->setGravity(host_->user, OBJ_MIA_BODY, 1);
        host_->setActive(host_->user, OBJ_CELL_PHONE, 0);
        host_->play(host_->user, SND_BODY_FALL, 0);
        Yield(r, 5.0f); break;
    case 1:  host_->play(host_->user, SND_CELL_ANSWER, 0); Line(r, ">Hello?... Annie?...", 2.0f); break;
    case 2:  Line(r, "HELP ME!!!", 2.0f); break;
    case 3:  Line(r, ">Hello? Who is this?", 2.0f); break;
    case 4:  Line(r, "Help!.. I am trapped in this house!!!!..", 3.0f); break;
    case 5:  Line(r, ">What house? Who are you? Where is Annie?", 3.0f); break;
    case 6:  Line(r, "GET ME THE FUCK OUT OF HERE!!!", 2.0f); break;
    case 7:  Line(r, ">What the.. Calm down, are you in the house? I'm coming.. Is Annie there?", 4.0f); break;
    case 8:  Line(r, "I.. can't... talk about that right now...", 3.0f); break;
    case 9:  Line(r, ">I'll be there in a couple of seconds. You've got some explaining to do!", 4.0f); break;
    case 10: Line(r, "'CALL ENDED'", 3.0f); break;
    case 11: Line(r, "", 5.0f); break;
    default:
        host_->setActive(host_->user, OBJ_JEEP, 1);
        callEnded = true;
        End(r); break;
    }
}

/* ----------------------------------------------------------------------------------------------------------
 * Story::StepAttendPhone - attendPhone.OnTriggerEnter (el telefono fijo). Al atenderlo: se apaga el ruido de la
 * tele, deja de sonar el telefono y se oye una voz que dice "TURN AROUND..."; 3 s despues se enciende el objeto
 * del enemigo (Lurker) y 2 s mas tarde se carga la escena de persecucion "Scene2".
 * ---------------------------------------------------------------------------------------------------------- */
void Story::StepAttendPhone(Routine *r)
{
    switch (r->state) {
    case 0:
        host_->setActive(host_->user, OBJ_TV_NOISE, 0);
        host_->stop(host_->user, SND_PHONE_RING);
        host_->play(host_->user, SND_TURN_AROUND, 0);
        Line(r, "TURN AROUND...", 3.0f); break;
    case 1:
        Say("");
        host_->setActive(host_->user, OBJ_LURKER, 1);
        Yield(r, 2.0f); break;
    default:
        host_->loadLevel(host_->user, "Scene2");
        End(r); break;
    }
}

/* Story::StepLoadScene - loadScene.callMenu (level0): espera 4 s mostrando la pantalla de carga y luego carga Scene1. */
void Story::StepLoadScene(Routine *r)
{
    if (r->state == 0) Yield(r, 4.0f);
    else { host_->loadLevel(host_->user, "Scene1"); End(r); }
}

/* Story::StepLoadMenu - loadMenu.callMenu (level3): espera 3 s, hace un fundido de 3 s (pendiente: el original
 * anima el alfa del material 'faderMat') y vuelve a la escena "Menu". */
void Story::StepLoadMenu(Routine *r)
{
    switch (r->state) {
    case 0: Yield(r, 3.0f); break;
    case 1: Yield(r, 3.0f); break;     /* aqui iria el fundido */
    default: host_->loadLevel(host_->user, "Menu"); End(r); break;
    }
}

} /* namespace pz */
