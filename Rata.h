#pragma once
#include <cstdlib>
// SI TE PREGUNTAN: hay 5, solo en el altillo. Cada una tiene un color de llave.
// Camina a un punto al azar. Juego llama cercaDe y, si pulsas E, recoger().
// Despues ya no se dibuja. La llave queda en Juego::llaves y no se gasta.
#include "Sprite.h"

//HAMP Explica: camina a un punto al azar y, al llegar, elige otro.
enum EstadoRata { IrB, PausaA };

class Rata : public Sprite
{
private:
	int id;
	int llave;
	int ax, ay, bx, by;
	int radio;
	int ticksVisible;
	int ticksOculta;
	int reloj;
	int metaX, metaY;
	EstadoRata estado;
	bool recogida;

	void elegirMeta()
	{
		int minX = ax < bx ? ax : bx;
		int maxX = ax > bx ? ax : bx;
		int minY = ay < by ? ay : by;
		int maxY = ay > by ? ay : by;
		int x0 = minX - 180;
		int x1 = maxX + 180;
		int y0 = minY - 150;
		int y1 = maxY + 150;
		if (x0 < 80) x0 = 80;
		if (x1 > 2320) x1 = 2320;
		if (y0 < 220) y0 = 220;
		if (y1 > 640) y1 = 640;
		if (x1 <= x0) x1 = x0 + 40;
		if (y1 <= y0) y1 = y0 + 40;
		metaX = x0 + rand() % (x1 - x0);
		metaY = y0 + rand() % (y1 - y0);
	}

	void elegirFila() override
	{
		//HAMP Explica: dos filas por color. Par = izquierda, impar = derecha.
		if (dx < 0) indiceY = id * 2;
		else if (dx > 0) indiceY = id * 2 + 1;
	}

public:
	Rata(int id, int llave, int ax, int ay, int bx, int by, int vel, int ticksVisible, int ticksOculta, int radio)
		: Sprite(0, 0, 96, 96, 10, 4)
	{
		this->id = id;
		this->llave = llave;
		this->ax = ax;
		this->ay = ay;
		this->bx = bx;
		this->by = by;
		this->radio = radio;
		this->ticksVisible = ticksVisible;
		this->ticksOculta = ticksOculta;
		velocidad = vel;
		if (velocidad < 1) velocidad = 1;
		estado = IrB;
		reloj = 0;
		recogida = false;
		altoCelda = 200;
		lineaPie = 184;
		indiceY = id * 2 + 1;
		indiceX = 0;
		elegirMeta();
		ponerPies(metaX, metaY);
		elegirMeta();
		anclar();
		dirAtlas = 3;
	}

	//HAMP Explica: si estaba quieta al entrar al altillo, vuelve a caminar.
	void despertar()
	{
		if (recogida) return;
		if (estado == IrB) return;
		estado = IrB;
		reloj = 0;
		elegirMeta();
	}

	void mover(Direccion tecla, int limiteAncho, int limiteAlto) override
	{
		(void)tecla;
		(void)limiteAncho;
		(void)limiteAlto;
		if (recogida) return;

		if (estado == PausaA)
		{
			dx = 0;
			dy = 0;
			indiceX = 0;
			reloj--;
			if (reloj <= 0)
			{
				estado = IrB;
				elegirMeta();
			}
			return;
		}

		//HAMP Explica: de vez en cuando cambia de rumbo antes de llegar.
		if (rand() % 36 == 0) elegirMeta();
		if (caminarHacia(metaX, metaY))
		{
			estado = PausaA;
			reloj = 2 + rand() % 5;
		}
	}

	void desviar()
	{
		dx = 0;
		dy = 0;
		int izq = ax < bx ? ax : bx;
		int der = ax > bx ? ax : bx;
		metaX = (getPieX() - izq <= der - getPieX()) ? izq : der;
		metaY = ay;
		estado = IrB;
	}

	bool estaVisible() { return !recogida; }
	bool getRecogida() { return recogida; }
	void recoger() { recogida = true; }
	int getLlave() { return llave; }
	int getRadio() { return radio; }
	int getAX() { return ax; }
	int getAY() { return ay; }
	int getBX() { return bx; }
	int getBY() { return by; }
	int getIdRata() { return id; }

	bool cercaDe(int px, int py)
	{
		if (!estaVisible()) return false;
		int vx = getPieX() - px;
		int vy = getPieY() - py;
		return vx * vx + vy * vy <= radio * radio;
	}
};
