#pragma once
#include "Sprite.h"

// SI TE PREGUNTAN: camina a izquierda y derecha entre el corral 2 y el 3.
// No abre portones. cercaDe le dice a Juego que el jugador esta a menos de 90.
// Quien abre es Juego::abrirConCuervo: todos los corrales de las llaves que ya tienes.
// No bloquea el paso.

//HAMP Explica: el cuervo guia. Camina despacio a izquierda y derecha
// y se queda un momento en cada extremo. No vuela y no bloquea el paso.
class Cuervo : public Sprite
{
private:
	int casaX;
	int casaY;
	int metaX;
	int alcance;
	int espera;
	int sentido;

	void elegirFila() override
	{
		if (dx < 0) indiceY = 2;
		else if (dx > 0) indiceY = 3;
		else indiceY = 0;
	}

public:
	Cuervo(int pieX, int pieY) : Sprite(0, 0, 48, 44, 4, 4)
	{
		velocidad = 1;
		altoCelda = 384;
		lineaPie = 350;
		indiceX = 0;
		indiceY = 0;
		casaX = pieX;
		casaY = pieY;
		alcance = 32;
		sentido = 1;
		metaX = casaX + alcance;
		espera = 18;
		ponerPies(pieX, pieY);
		anclar();
	}

	void mover(Direccion tecla, int limiteAncho, int limiteAlto) override
	{
		(void)tecla;
		(void)limiteAncho;
		(void)limiteAlto;

		if (espera > 0)
		{
			espera--;
			dx = 0;
			dy = 0;
			indiceX = 0;
			indiceY = 0;
			return;
		}

		int px = getPieX();
		int avance = paso();
		if (avance < 1) avance = 1;
		int falta = metaX - px;
		if (falta < 0) falta = -falta;

		if (falta <= avance)
		{
			ponerPies(metaX, casaY);
			sentido = -sentido;
			metaX = casaX + sentido * alcance;
			espera = 48;
			dx = 0;
			dy = 0;
			indiceX = 0;
			indiceY = 0;
			return;
		}

		ponerPies(px + sentido * avance, casaY);
		dx = sentido;
		dy = 0;
		elegirFila();
		ticksPaso++;
		if (ticksPaso >= 6)
		{
			ticksPaso = 0;
			indiceX++;
			if (indiceX >= columnas) indiceX = 0;
		}
	}

	//HAMP Explica: el jugador habla con el si se acerca a los pies, no al dibujo entero.
	bool cercaDe(int px, int py)
	{
		int vx = getPieX() - px;
		int vy = getPieY() - py;
		return vx * vx + vy * vy <= 90 * 90;
	}
};
