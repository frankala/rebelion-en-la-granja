#pragma once

namespace RebelionGranja
{
	using namespace System;
	using namespace System::Drawing;
	using namespace System::Drawing::Drawing2D;

	inline void dibujarCaida(Graphics^ g, Bitmap^ cuerpo, float x, float y, float ancho, bool haciaDerecha)
	{
		if (cuerpo == nullptr) return;
		float alto = ancho * cuerpo->Height / cuerpo->Width;
		RectangleF destino(x - ancho / 2, y - alto + ancho * 0.06f, ancho, alto);
		SolidBrush^ sombra = gcnew SolidBrush(Color::FromArgb(100, 16, 11, 10));
		g->FillEllipse(sombra, x - ancho * 0.43f, y - ancho * 0.07f, ancho * 0.86f, ancho * 0.14f);
		delete sombra;
		auto estado = g->Save();
		if (haciaDerecha)
		{
			g->TranslateTransform(x, 0);
			g->ScaleTransform(-1, 1);
			destino.X = -ancho / 2;
		}
		g->DrawImage(cuerpo, destino);
		g->Restore(estado);
	}

	inline void dibujarDerrota(Graphics^ g, int ancho, int alto, String^ causa, Color tono)
	{
		auto estado = g->Save();
		float escala = Math::Min(ancho / 1280.0f, alto / 720.0f);
		if (escala <= 0) { g->Restore(estado); return; }
		g->ScaleTransform(escala, escala);
		float w = ancho / escala, h = alto / escala;
		SolidBrush^ velo = gcnew SolidBrush(Color::FromArgb(45, tono));
		g->FillRectangle(velo, 0.0f, 0.0f, w, h);
		RectangleF pie(0, h * 0.62f, w, h * 0.38f);
		LinearGradientBrush^ fondo = gcnew LinearGradientBrush(pie, Color::FromArgb(0, tono),
			Color::FromArgb(245, tono), LinearGradientMode::Vertical);
		g->FillRectangle(fondo, pie);
		StringFormat^ centro = gcnew StringFormat();
		centro->Alignment = StringAlignment::Center;
		Font^ titulo = gcnew Font(L"Georgia", 36, FontStyle::Bold, GraphicsUnit::Pixel);
		Font^ texto = gcnew Font(L"Segoe UI", 19, FontStyle::Regular, GraphicsUnit::Pixel);
		g->DrawString(L"HAS MUERTO", titulo, Brushes::MistyRose, RectangleF(0, h - 151, w, 46), centro);
		g->DrawString(causa, texto, Brushes::WhiteSmoke, RectangleF(0, h - 101, w, 31), centro);
		g->DrawString(L"Enter  /  R  ·  Reintentar     Esc  ·  Pausa", texto, Brushes::Silver,
			RectangleF(0, h - 59, w, 29), centro);
		delete texto; delete titulo; delete centro; delete fondo; delete velo;
		g->Restore(estado);
	}
}
