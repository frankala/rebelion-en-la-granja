#pragma once
#include <msclr/gcroot.h>
#include <string>

// Hoja de accion de los niveles 2 y 3.
// Una imagen 8x8, 64 cuadros en orden, de izquierda a derecha y de arriba abajo.
// El cuadro avanza con el tiempo: 40 por segundo, 64 cuadros son 1,6 s.
// La hoja mira a la derecha. A la izquierda solo se refleja el cuadro actual.
struct FichaAccion
{
	bool bucle;
	int proyectil;
	int listo;
	int entrega;
	int tendido;
};

// Los numeros salen del manifiesto. No se adivinan por el nombre del archivo.
inline FichaAccion fichaAccion(const std::string& id)
{
	FichaAccion f;
	f.bucle = false;
	f.proyectil = -1;
	f.listo = -1;
	f.entrega = -1;
	f.tendido = -1;
	if (id == "bola_de_nieve/sigilo" || id == "napoleon/caminar_n3" || id == "napoleon/caminar_armado"
		|| id == "jones/caminar" || id == "humano_botella/caminar" || id == "humano_horca/caminar"
		|| id == "humano_llaves/caminar" || id == "perro_guardian/alerta" || id == "perro_guardian/perseguir"
		|| id == "escolta_rojo/caminar" || id == "escolta_azul/caminar" || id == "cuervo/volar"
		|| id == "vaca/celebrar" || id == "oveja/celebrar" || id == "gallina/celebrar"
		|| id == "boxer/caminar" || id == "vaca/salir_corral" || id == "oveja/salir_corral"
		|| id == "gallina/salir_corral" || id == "rata/caminar"
		|| id == "efectos/herradura_proyectil" || id == "efectos/botella_vuelo" || id == "efectos/botella_cerveza_giro"
		|| id == "efectos/perdigones" || id == "efectos/polvo_embestida")
		f.bucle = true;
	if (id == "boxer/lanzar_herradura" || id == "humano_botella/lanzar_botella"
		|| id == "jones/apuntar_disparar" || id == "napoleon/disparar_escopeta"
		|| id == "escolta_rojo/apuntar_disparar" || id == "escolta_azul/apuntar_disparar")
		f.proyectil = 37;
	if (id == "humano_botella/beber_lanzar_botella") f.proyectil = 40;
	if (id == "jones/recargar" || id == "napoleon/recargar")
		f.listo = 55;
	if (id == "humano_llaves/entregar_llaves")
		f.entrega = 50;
	if (id == "boxer/caida_final")
		f.tendido = 48;
	return f;
}

// Reproduce una hoja. El centro se usa en proyectiles. El pie, en personajes.
class ReproductorAccion
{
public:
	ReproductorAccion()
	{
		acumMs = 0;
		cuadro = 0;
		cuadroPrevio = 0;
		bucle = false;
		activa = false;
		terminada = false;
		izquierda = false;
		centro = false;
		proyectil = listo = entrega = tendido = -1;
		hechoProyectil = hechoListo = hechoEntrega = false;
		tomoProyectil = tomoListo = tomoEntrega = false;
	}

	void soltar()
	{
		activa = false;
		terminada = true;
	}

	void empezar(System::Drawing::Bitmap^ imagen, const FichaAccion& ficha, bool mirarIzquierda, bool anclarCentro)
	{
		hoja = imagen;
		bucle = ficha.bucle;
		proyectil = ficha.proyectil;
		listo = ficha.listo;
		entrega = ficha.entrega;
		tendido = ficha.tendido;
		izquierda = mirarIzquierda;
		centro = anclarCentro;
		acumMs = 0;
		cuadro = 0;
		cuadroPrevio = 0;
		activa = imagen != nullptr;
		terminada = imagen == nullptr;
		hechoProyectil = hechoListo = hechoEntrega = false;
		tomoProyectil = tomoListo = tomoEntrega = false;
	}

	void avanzar(int milis)
	{
		if (!activa || terminada || static_cast<System::Drawing::Bitmap^>(hoja) == nullptr) return;
		if (milis < 0) milis = 0;
		cuadroPrevio = cuadro;
		acumMs += milis;
		if (bucle)
		{
			while (acumMs >= 1600.0) acumMs -= 1600.0;
			cuadro = (int)(acumMs / 25.0);
			if (cuadro > 63) cuadro = 63;
			return;
		}
		int siguiente = (int)(acumMs / 25.0);
		if (siguiente >= 64)
		{
			cuadro = 63;
			terminada = true;
		}
		else cuadro = siguiente;
		marcar(proyectil, hechoProyectil);
		marcar(listo, hechoListo);
		marcar(entrega, hechoEntrega);
	}

	int cuadroActual() { return cuadro; }
	bool terminadaYa() { return terminada; }
	bool enCurso() { return activa && !terminada; }
	bool estaTendido() { return tendido >= 0 && cuadro >= tendido; }
	bool tomarProyectil() { return tomar(hechoProyectil, tomoProyectil); }
	bool tomarListo() { return tomar(hechoListo, tomoListo); }
	bool tomarEntrega() { return tomar(hechoEntrega, tomoEntrega); }

	void dibujar(System::Drawing::Graphics^ g, int anclaX, int anclaY, int destAncho, int destAlto)
	{
		System::Drawing::Bitmap^ imagen = hoja;
		if (!activa || imagen == nullptr || destAncho < 1 || destAlto < 1) return;
		int celda = cuadro;
		if (celda < 0) celda = 0;
		if (celda > 63) celda = 63;
		int col = celda % 8;
		int fila = celda / 8;
		System::Drawing::Rectangle origen(col * 256, fila * 256, 256, 256);
		float dw = (float)destAncho;
		float dh = (float)destAlto;
		float ax = centro ? dw * 0.5f : dw * (128.0f / 256.0f);
		float ay = centro ? dh * 0.5f : dh * (235.0f / 256.0f);
		float x = (float)anclaX - ax;
		float y = (float)anclaY - ay;
		System::Drawing::Drawing2D::InterpolationMode modo = g->InterpolationMode;
		g->InterpolationMode = System::Drawing::Drawing2D::InterpolationMode::HighQualityBilinear;
		if (izquierda)
			g->DrawImage(imagen, System::Drawing::RectangleF(x + dw, y, -dw, dh), origen, System::Drawing::GraphicsUnit::Pixel);
		else
			g->DrawImage(imagen, System::Drawing::RectangleF(x, y, dw, dh), origen, System::Drawing::GraphicsUnit::Pixel);
		g->InterpolationMode = modo;
	}

private:
	void marcar(int marca, bool& hecho)
	{
		if (marca < 0 || hecho) return;
		if (cuadroPrevio < marca && cuadro >= marca) hecho = true;
	}

	bool tomar(bool hecho, bool& tomado)
	{
		if (!hecho || tomado) return false;
		tomado = true;
		return true;
	}

	msclr::gcroot<System::Drawing::Bitmap^> hoja;
	double acumMs;
	int cuadro;
	int cuadroPrevio;
	bool bucle;
	bool activa;
	bool terminada;
	bool izquierda;
	bool centro;
	int proyectil;
	int listo;
	int entrega;
	int tendido;
	bool hechoProyectil;
	bool hechoListo;
	bool hechoEntrega;
	bool tomoProyectil;
	bool tomoListo;
	bool tomoEntrega;
};
