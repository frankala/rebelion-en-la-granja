#pragma once
#include <cmath>

// Herradura de Boxer, bala de Jones o botella de los patrulleros.
// x,y es el punto del mapa. vx,vy van en pixeles por milisegundo.
class Proyectil
{
public:
	enum class Tipo { Herradura, Bala, Botella };

	float x, y;
	float xAntes, yAntes;
	float verX, verY;
	float vx, vy;
	Tipo tipo;
	bool activa;
	bool enPiso;
	float recorrido;
	float alcance;
	int edad;
	int dano;
	int filaGiro;

	Proyectil(float x, float y, float vx, float vy, Tipo tipo)
	{
		this->x = x;
		this->y = y;
		this->vx = vx;
		this->vy = vy;
		this->tipo = tipo;
		activa = true;
		enPiso = false;
		recorrido = 0;
		alcance = 0;
		edad = 0;
		dano = 1;
		xAntes = x;
		yAntes = y;
		verX = x;
		verY = y;
		filaGiro = 0;
		fijarFila();
	}

	bool esHerradura() const { return tipo == Tipo::Herradura; }

	void anclar()
	{
		xAntes = x;
		yAntes = y;
		verX = x;
		verY = y;
	}

	void aplicarVisual(float alfa)
	{
		if (alfa < 0) alfa = 0;
		if (alfa > 1) alfa = 1;
		verX = xAntes + (x - xAntes) * alfa;
		verY = yAntes + (y - yAntes) * alfa;
	}

	void avanzar(int ms)
	{
		if (ms < 1) ms = 1;
		if (enPiso) return;
		x += vx * ms;
		y += vy * ms;
		edad += ms;
		if (!esHerradura() && edad > 2300) activa = false;
	}

	//HAMP Explica: este, sureste, sur, suroeste, oeste, noroeste, norte, noreste.
	void fijarFila()
	{
		float ang = atan2f(vy, vx);
		int fila = (int)floorf(ang / (3.14159265f / 4.0f) + 0.5f);
		fila = (fila % 8 + 8) % 8;
		filaGiro = fila;
	}
};
