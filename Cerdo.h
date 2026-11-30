#pragma once
#include "Sprite.h"

// SI TE PREGUNTAN: esta clase ES el jugador, el Viejo Mayor.
// Se llama Cerdo por la estructura de la clase, pero Juego la dibuja
// con viejo_mayor.png. Nace en el pasillo. mover pasa la flecha a dx, dy
// y elegirFila pone la fila: 0 abajo, 1 arriba, 2 izquierda, 3 derecha.
// El limite del mapa no esta aqui: lo recorta Juego::bloqueado.

//HAMP Explica: en este nivel el jugador es el Viejo Mayor.
// El libera a los animales. La hoja tiene 4 filas:
// abajo, arriba, izquierda, derecha.
class Cerdo : public Sprite
{
private:
	Direccion direccion;

	void elegirFila() override
	{
		if (dy < 0) direccion = Arriba;
		else if (dy > 0) direccion = Abajo;
		else if (dx < 0) direccion = Izquierda;
		else if (dx > 0) direccion = Derecha;

		if (direccion == Abajo) indiceY = 0;
		if (direccion == Arriba) indiceY = 1;
		if (direccion == Izquierda) indiceY = 2;
		if (direccion == Derecha) indiceY = 3;
	}

public:
	Cerdo(int pieX, int pieY) : Sprite(0, 0, 92, 100, 4, 4)
	{
		velocidad = 14;
		altoCelda = 384;
		lineaPie = 350;
		direccion = Abajo;
		indiceY = 0;
		ponerPies(pieX, pieY);
		anclar();
	}

	void cambiarTamano(int nuevoAncho, int nuevoAlto)
	{
		int px = getPieX(), py = getPieY();
		ancho = nuevoAncho;
		alto = nuevoAlto;
		ponerPies(px, py);
		anclar();
	}

	void cambiarRitmo(int paso) { velocidad = paso; }

	Direccion getDireccion() { return direccion; }
	void mirarHacia(int dir) { mirarAtlas(dir); }

	void mirarAbajo()
	{
		direccion = Abajo;
		indiceX = 0;
		indiceY = 0;
		mirarAtlas(0);
	}

	//HAMP Explica: PASO 1 flecha a dx,dy y avance.
	// PASO 2 el limite del mapa lo recorta Juego con la huella.
	// PASO 3 la direccion elige la fila.
	// PASO 4 si camina, recorre las columnas. Quieto queda en 0.
	void mover(Direccion tecla, int limiteAncho, int limiteAlto) override
	{
		if (tecla != Ninguno)
		{
			direccion = tecla;
			dx = 0;
			dy = 0;
			if (tecla == Arriba) dy = -1;
			if (tecla == Abajo) dy = 1;
			if (tecla == Izquierda) dx = -1;
			if (tecla == Derecha) dx = 1;
			int avance = paso();
			x += dx * avance;
			y += dy * avance;
			elegirFila();
			animarPaso();
		}
		else
		{
			dx = 0;
			dy = 0;
			indiceX = 0;
			elegirFila();
		}

		//HAMP Explica: el recorte del mapa lo hace Juego con la huella, no este metodo.
		(void)limiteAncho;
		(void)limiteAlto;
	}
};
