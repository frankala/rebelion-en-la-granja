#include "pch.h"
#include "FrmSprite.h"
// SI TE PREGUNTAN: Sprite::milisegundos vive aqui porque es static.
// Juego lo pone en 30. paso() de Sprite usa ese valor para calcular el avance.

int Sprite::milisegundos = 30;
