#pragma once
#include <cmath>
// SI TE PREGUNTAN: Sprite es la clase base. Heredan Cerdo (el jugador),
// Animal, Rata y Cuervo. Guarda la posicion, la hoja de cuadros y la huella.
// El choque es getPies, no el dibujo entero. caminarHacia lleva a un punto.
using namespace System::Drawing;

//HAMP Explica: el mismo enum de la clase. Ninguno = no hay flecha pulsada.
enum Direccion { Abajo, Izquierda, Derecha, Arriba, Ninguno };

//HAMP Explica: todo lo que se anima hereda de Sprite.
// x,y es la esquina del dibujo. Los pies se calculan con lineaPie
// porque en este nivel el choque es la huella, no la cabeza.
class Sprite
{
protected:
	int x, y;
	int dx, dy;
	int ancho, alto;
	int filas, columnas;
	int indiceX, indiceY;
	int velocidad;
	int ticksPaso;
	int lineaPie;
	int altoCelda;
	int xAntes, yAntes;
	float verX, verY;
	int dirAtlas;
	int frameAtlas;
	int acumAtlas;
	int paradoAtlas;
	int pieAtlasX;
	int pieAtlasY;
	bool atlasListo;
	float visAtlasX;
	float visAtlasY;
	float recorridoAtlas;

public:
	//HAMP Explica: 30 es el paso de referencia. El reloj real puede ir mas seguido.
	static int milisegundos;

protected:

	//HAMP Explica: cada hoja ordena las filas distinto. El hijo elige indiceY.
	virtual void elegirFila() = 0;

	int paso()
	{
		int ms = milisegundos;
		if (ms < 1) ms = 30;
		int p = (velocidad * ms + 15) / 30;
		if (p < 1 && velocidad > 0) p = 1;
		return p;
	}

	void animarPaso()
	{
		//HAMP Explica: el cuerpo avanza cada tick. El dibujo cambia cada dos
		// para que las patas acompañen sin quedar congeladas ni vibrar.
		ticksPaso++;
		if (ticksPaso >= 2)
		{
			ticksPaso = 0;
			indiceX++;
			if (indiceX >= columnas) indiceX = 0;
		}
	}

public:
	Sprite(int x, int y, int ancho, int alto, int filas, int columnas)
	{
		this->x = x;
		this->y = y;
		this->ancho = ancho;
		this->alto = alto;
		this->filas = filas;
		this->columnas = columnas;
		dx = 0;
		dy = 0;
		indiceX = 0;
		indiceY = 0;
		velocidad = 0;
		ticksPaso = 0;
		lineaPie = alto;
		altoCelda = alto;
		if (altoCelda <= 0) altoCelda = 1;
		xAntes = x;
		yAntes = y;
		verX = (float)x;
		verY = (float)y;
		dirAtlas = 0;
		frameAtlas = 0;
		acumAtlas = 0;
		paradoAtlas = 0;
		pieAtlasX = x;
		pieAtlasY = y;
		atlasListo = false;
		visAtlasX = 0;
		visAtlasY = 0;
		recorridoAtlas = 0;
	}

	//HAMP Explica: guarda el sitio de antes del paso. El dibujo viaja entre los dos.
	void anclar()
	{
		xAntes = x;
		yAntes = y;
		verX = (float)x;
		verY = (float)y;
	}

	void aplicarVisual(float alfa)
	{
		if (alfa < 0) alfa = 0;
		if (alfa > 1) alfa = 1;
		verX = xAntes + (x - xAntes) * alfa;
		verY = yAntes + (y - yAntes) * alfa;
	}

	virtual ~Sprite() {}

	virtual void mover(Direccion tecla, int limiteAncho, int limiteAlto) = 0;

	//HAMP Explica: camina hacia un punto del mapa. True cuando ya llego.
	// La velocidad es el paso. dx y dy quedan solo con el signo.
	bool caminarHacia(int metaX, int metaY)
	{
		int px = getPieX();
		int py = getPieY();
		int vx = metaX - px;
		int vy = metaY - py;
		int dist2 = vx * vx + vy * vy;
		int avance = paso();
		if (dist2 <= avance * avance)
		{
			ponerPies(metaX, metaY);
			dx = 0;
			dy = 0;
			indiceX = 0;
			return true;
		}

		float dist = sqrtf((float)dist2);
		int pasoX = (int)(vx / dist * avance);
		int pasoY = (int)(vy / dist * avance);
		if (pasoX == 0 && vx != 0) pasoX = vx > 0 ? 1 : -1;
		if (pasoY == 0 && vy != 0) pasoY = vy > 0 ? 1 : -1;
		ponerPies(px + pasoX, py + pasoY);

		dx = 0;
		dy = 0;
		int ax = vx < 0 ? -vx : vx;
		int ay = vy < 0 ? -vy : vy;
		if (ax >= ay) dx = vx > 0 ? 1 : -1;
		else dy = vy > 0 ? 1 : -1;
		elegirFila();
		animarPaso();
		return false;
	}

	void dibujar(Graphics^ g, Bitmap^ imagen)
	{
		int anchoCelda = imagen->Width / columnas;
		int altoReal = imagen->Height / filas;
		System::Drawing::Rectangle origen(indiceX * anchoCelda, indiceY * altoReal, anchoCelda, altoReal);
		System::Drawing::RectangleF destino(verX, verY, (float)ancho, (float)alto);
		g->DrawImage(imagen, destino, origen, GraphicsUnit::Pixel);
	}

	// Hoja 8x8. No mueve los pies: solo elige el cuadro.
	// horizontal es la rata: 32 a la izquierda (filas 0-3) y 32 a la derecha (filas 4-7).
	void dibujarAtlas(Graphics^ g, Bitmap^ imagen, bool horizontal)
	{
		if (imagen == nullptr) return;
		int celdaW = imagen->Width / 8;
		int celdaH = imagen->Height / 8;
		if (celdaW < 1 || celdaH < 1) return;

		int frame = frameAtlas;
		int fila;
		int col;
		if (horizontal)
		{
			if (frame < 0) frame = 0;
			if (frame > 31) frame = 31;
			col = frame % 8;
			fila = (dirAtlas == 2) ? (frame / 8) : (4 + frame / 8);
		}
		else
		{
			if (frame < 0) frame = 0;
			if (frame > 15) frame = 15;
			int dir = dirAtlas;
			if (dir < 0 || dir > 3) dir = 0;
			fila = dir * 2 + frame / 8;
			col = frame % 8;
		}

		System::Drawing::Rectangle origen(col * celdaW, fila * celdaH, celdaW, celdaH);
		System::Drawing::RectangleF destino(verX, verY, (float)ancho, (float)alto);
		System::Drawing::Drawing2D::InterpolationMode modo = g->InterpolationMode;
		System::Drawing::Drawing2D::PixelOffsetMode borde = g->PixelOffsetMode;
		g->InterpolationMode = System::Drawing::Drawing2D::InterpolationMode::HighQualityBilinear;
		g->PixelOffsetMode = System::Drawing::Drawing2D::PixelOffsetMode::HighQuality;
		g->DrawImage(imagen, destino, origen, GraphicsUnit::Pixel);
		g->InterpolationMode = modo;
		g->PixelOffsetMode = borde;
	}

	// Deja una direccion quieta: 0 abajo, 1 arriba, 2 izquierda, 3 derecha.
	void mirarAtlas(int dir)
	{
		if (dir < 0 || dir > 3) dir = 0;
		dirAtlas = dir;
		frameAtlas = 0;
		acumAtlas = 0;
		paradoAtlas = 80;
		recorridoAtlas = 0;
		dx = 0;
		dy = 0;
	}

	// La pantalla ya se mueve cada 8 ms, entre los pasos de 30 ms.
	// Cada vez que ese dibujo avanza unos pixeles, pasa al cuadro siguiente.
	// 16 cuadros cubren el mismo trecho que antes cubrian 4. La rata usa sus 32.
	// Quieto, o un salto de escena, no mueve las patas.
	void avanzarAtlas(int milis, bool quiereCaminar, int tope)
	{
		if (tope < 1) tope = 1;
		if (milis < 0) milis = 0;
		if (frameAtlas < 0 || frameAtlas >= tope) frameAtlas = 0;

		float fx = verX + ancho * 0.5f;
		float fy = verY + alto * (float)lineaPie / (float)altoCelda;
		if (!atlasListo)
		{
			visAtlasX = fx;
			visAtlasY = fy;
			atlasListo = true;
		}
		float mx = fx - visAtlasX;
		float my = fy - visAtlasY;
		visAtlasX = fx;
		visAtlasY = fy;
		float dist = sqrtf(mx * mx + my * my);
		if (dist > 28.0f) dist = 0;

		if (quiereCaminar)
		{
			if (dy > 0) dirAtlas = 0;
			else if (dy < 0) dirAtlas = 1;
			else if (dx < 0) dirAtlas = 2;
			else if (dx > 0) dirAtlas = 3;
		}

		if (!quiereCaminar || dist < 0.15f)
		{
			paradoAtlas += milis;
			if (paradoAtlas >= 80)
			{
				paradoAtlas = 80;
				frameAtlas = 0;
				recorridoAtlas = 0;
			}
			return;
		}
		paradoAtlas = 0;

		float pasoPx = (float)velocidad;
		if (pasoPx < 1.0f) pasoPx = 1.0f;
		float cada = pasoPx * 8.0f / (float)tope;
		if (cada < 0.65f) cada = 0.65f;

		recorridoAtlas += dist;
		if (recorridoAtlas >= cada)
		{
			recorridoAtlas -= cada;
			if (recorridoAtlas > cada) recorridoAtlas = cada * 0.5f;
			frameAtlas++;
			if (frameAtlas >= tope) frameAtlas = 0;
		}
	}

	//HAMP Explica: el choque es la huella bajo las patas, no el PNG entero.
	System::Drawing::Rectangle getRectangle()
	{
		return getPies();
	}

	System::Drawing::Rectangle getPies()
	{
		int pieX = getPieX();
		int pieY = getPieY();
		int w = ancho / 3;
		if (w < 24) w = 24;
		int h = 18;
		return System::Drawing::Rectangle(pieX - w / 2, pieY - h / 2, w, h);
	}

	void dibujarRecorte(Graphics^ g, Bitmap^ celda, float pieX, float pieY, float s)
	{
		if (celda == nullptr) return;
		if (s < 0.2f) s = 0.2f;
		float dw = ancho * s;
		float dh = alto * s;
		float pieLocal = dh * (float)lineaPie / (float)altoCelda;
		g->DrawImage(celda, System::Drawing::RectangleF(pieX - dw / 2.0f, pieY - pieLocal, dw, dh));
	}

	void dibujarRectangulo(Graphics^ g)
	{
		System::Drawing::Rectangle r = getPies();
		g->DrawRectangle(Pens::Red, r);
	}

	int getPieX() { return x + ancho / 2; }
	float getPieVisualY() { return verY + (alto * (float)lineaPie / (float)altoCelda); }
	System::Drawing::Rectangle getCuerpoVisual() { return System::Drawing::Rectangle((int)verX, (int)verY, ancho, alto); }
	int getPieY() { return y + (alto * lineaPie / altoCelda); }

	void ponerPies(int pieX, int pieY)
	{
		x = pieX - ancho / 2;
		y = pieY - (alto * lineaPie / altoCelda);
	}

	int getX() { return x; }
	int getY() { return y; }
	void setX(int valor) { x = valor; }
	void setY(int valor) { y = valor; }
	int getAncho() { return ancho; }
	int getAlto() { return alto; }
	int getIndiceX() { return indiceX; }
	int getDirAtlas() { return dirAtlas; }
	int getIndiceY() { return indiceY; }
	int getFilas() { return filas; }
	int getColumnas() { return columnas; }
	int getDx() { return dx; }
	int getDy() { return dy; }
};
