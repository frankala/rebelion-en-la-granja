#pragma once
#include "FrmSprite.h"
#include "FrmCinematica.h"
// SI TE PREGUNTAN: es el menu. main abre esta ventana, no el juego directo.
// Iniciar juego la esconde y abre FrmSprite con ShowDialog.
// Al cerrar el nivel vuelves aqui. Salir cierra el programa.
// No tiene timer ni sprites. Solo pinta el titulo y los dos botones.

namespace RebelionGranja
{
	using namespace System;
	using namespace System::Windows::Forms;
	using namespace System::Drawing;
	using namespace System::IO;

	//HAMP Explica: esta ventana solo arranca la partida. El juego sigue en FrmSprite.
	public ref class FrmInicio : public Form
	{
	public:
		FrmInicio(void)
		{
			InitializeComponent();
			String^ guardar = Path::Combine(Application::StartupPath, "datos", "progreso.txt");
			if (File::Exists(guardar))
			{
				Button^ seguir = gcnew Button();
				seguir->Name = L"seguir";
				seguir->Text = L"Continuar";
				seguir->Font = gcnew Drawing::Font(L"Georgia", 16, FontStyle::Bold);
				seguir->Size = System::Drawing::Size(280, 48);
				seguir->FlatStyle = FlatStyle::Flat;
				seguir->BackColor = Color::FromArgb(92, 64, 36);
				seguir->ForeColor = Color::FromArgb(236, 226, 206);
				seguir->Cursor = Cursors::Hand;
				seguir->Click += gcnew EventHandler(this, &FrmInicio::btnContinuar_Click);
			this->Controls->Add(seguir);
			acomodar();
		}
		}

	protected:
		~FrmInicio()
		{
			if (components) delete components;
		}

	private:
		System::ComponentModel::IContainer^ components;
		Button^ btnIniciar;
		Button^ btnNivel2;
		Button^ btnNivel3;
		Button^ btnSalir;
		Drawing::Font^ fuenteTitulo;
		Drawing::Font^ fuenteCuerpo;

		void InitializeComponent(void)
		{
			this->components = gcnew System::ComponentModel::Container();
			this->btnIniciar = gcnew Button();
			this->btnNivel2 = gcnew Button();
			this->btnNivel3 = gcnew Button();
			this->btnSalir = gcnew Button();
			this->fuenteTitulo = gcnew Drawing::Font(L"Georgia", 32, FontStyle::Bold);
			this->fuenteCuerpo = gcnew Drawing::Font(L"Georgia", 14, FontStyle::Regular);

			this->btnIniciar->Name = L"n1";
			this->btnIniciar->Text = L"Nivel 1";
			this->btnIniciar->Font = gcnew Drawing::Font(L"Georgia", 16, FontStyle::Bold);
			this->btnIniciar->Size = System::Drawing::Size(280, 48);
			this->btnIniciar->Location = System::Drawing::Point(0, 0);
			this->btnIniciar->FlatStyle = FlatStyle::Flat;
			this->btnIniciar->BackColor = Color::FromArgb(214, 168, 72);
			this->btnIniciar->ForeColor = Color::FromArgb(32, 24, 18);
			this->btnIniciar->Cursor = Cursors::Hand;
			this->btnIniciar->Click += gcnew EventHandler(this, &FrmInicio::btnIniciar_Click);

			this->btnNivel2->Name = L"n2";
			this->btnNivel2->Text = L"Nivel 2";
			this->btnNivel2->Font = gcnew Drawing::Font(L"Georgia", 16, FontStyle::Bold);
			this->btnNivel2->Size = System::Drawing::Size(280, 48);
			this->btnNivel2->FlatStyle = FlatStyle::Flat;
			this->btnNivel2->BackColor = Color::FromArgb(92, 64, 36);
			this->btnNivel2->ForeColor = Color::FromArgb(236, 226, 206);
			this->btnNivel2->Cursor = Cursors::Hand;
			this->btnNivel2->Click += gcnew EventHandler(this, &FrmInicio::btnNivel2_Click);

			this->btnNivel3->Name = L"n3";
			this->btnNivel3->Text = L"Nivel 3";
			this->btnNivel3->Font = gcnew Drawing::Font(L"Georgia", 16, FontStyle::Bold);
			this->btnNivel3->Size = System::Drawing::Size(280, 48);
			this->btnNivel3->FlatStyle = FlatStyle::Flat;
			this->btnNivel3->BackColor = Color::FromArgb(72, 52, 40);
			this->btnNivel3->ForeColor = Color::FromArgb(236, 226, 206);
			this->btnNivel3->Cursor = Cursors::Hand;
			this->btnNivel3->Click += gcnew EventHandler(this, &FrmInicio::btnNivel3_Click);

			this->btnSalir->Name = L"salir";
			this->btnSalir->Text = L"Salir";
			this->btnSalir->Font = gcnew Drawing::Font(L"Georgia", 16, FontStyle::Bold);
			this->btnSalir->Size = System::Drawing::Size(280, 48);
			this->btnSalir->Location = System::Drawing::Point(0, 0);
			this->btnSalir->FlatStyle = FlatStyle::Flat;
			this->btnSalir->BackColor = Color::FromArgb(48, 40, 34);
			this->btnSalir->ForeColor = Color::FromArgb(232, 190, 96);
			this->btnSalir->FlatAppearance->BorderColor = Color::FromArgb(214, 168, 72);
			this->btnSalir->FlatAppearance->BorderSize = 2;
			this->btnSalir->Cursor = Cursors::Hand;
			this->btnSalir->Click += gcnew EventHandler(this, &FrmInicio::btnSalir_Click);

			this->Controls->Add(this->btnIniciar);
			this->Controls->Add(this->btnNivel2);
			this->Controls->Add(this->btnNivel3);
			this->Controls->Add(this->btnSalir);
			this->FormBorderStyle = System::Windows::Forms::FormBorderStyle::None;
			this->StartPosition = System::Windows::Forms::FormStartPosition::Manual;
			this->MaximizedBounds = Screen::PrimaryScreen->Bounds;
			this->Bounds = Screen::PrimaryScreen->Bounds;
			this->WindowState = System::Windows::Forms::FormWindowState::Maximized;
			this->BackColor = Color::FromArgb(28, 22, 18);
			this->Text = L"Rebelion en la granja";
			this->DoubleBuffered = true;
			this->Paint += gcnew PaintEventHandler(this, &FrmInicio::FrmInicio_Paint);
			this->Resize += gcnew EventHandler(this, &FrmInicio::FrmInicio_Resize);
			acomodar();
		}

		void acomodar()
		{
			int w = this->ClientSize.Width;
			int h = this->ClientSize.Height;
			if (w < 1 || h < 1) return;
			int y = h / 2 + 10;
			int x = w / 2 - 140;
			if (y < 280) y = 280;
			for each (Control^ control in this->Controls)
			{
				if (control->Name == L"n1" || control->Name == L"n2" || control->Name == L"n3"
					|| control->Name == L"seguir" || control->Name == L"salir")
				{
					control->Location = System::Drawing::Point(x, y);
					y += 56;
				}
			}
		}

		System::Void FrmInicio_Resize(System::Object^ sender, System::EventArgs^ e)
		{
			acomodar();
			this->Invalidate();
		}

		void dibujarCentro(Graphics^ g, String^ texto, Drawing::Font^ fuente, Brush^ tinta, int y)
		{
			SizeF medida = g->MeasureString(texto, fuente);
			float x = (this->ClientSize.Width - medida.Width) / 2.0f;
			g->DrawString(texto, fuente, tinta, x, (float)y);
		}

		System::Void FrmInicio_Paint(System::Object^ sender, PaintEventArgs^ e)
		{
			Graphics^ g = e->Graphics;
			g->TextRenderingHint = System::Drawing::Text::TextRenderingHint::AntiAliasGridFit;
			SolidBrush^ oro = gcnew SolidBrush(Color::FromArgb(232, 190, 96));
			SolidBrush^ crema = gcnew SolidBrush(Color::FromArgb(236, 226, 206));
			SolidBrush^ tenue = gcnew SolidBrush(Color::FromArgb(176, 160, 132));
			Pen^ linea = gcnew Pen(Color::FromArgb(214, 168, 72), 2);

			int base = this->ClientSize.Height / 2 - 210;
			if (base < 40) base = 40;
			dibujarCentro(g, L"REBELION EN LA GRANJA", fuenteTitulo, oro, base);
			dibujarCentro(g, L"Granja Manor, Inglaterra", fuenteCuerpo, tenue, base + 70);
			g->DrawLine(linea, this->ClientSize.Width / 2 - 220, base + 115, this->ClientSize.Width / 2 + 220, base + 115);

			dibujarCentro(g, L"Jones se lleva el grano, los huevos y la leche.", fuenteCuerpo, crema, base + 150);
			dibujarCentro(g, L"Al amanecer una carreta se llevara a los marcados.", fuenteCuerpo, crema, base + 188);
			dibujarCentro(g, L"Esta noche los animales todavia estan encerrados.", fuenteCuerpo, crema, base + 226);

			delete oro;
			delete crema;
			delete tenue;
			delete linea;
		}

		System::Void btnIniciar_Click(System::Object^ sender, System::EventArgs^ e)
		{
			String^ guardar = Path::Combine(Application::StartupPath, "datos", "progreso.txt");
			if (File::Exists(guardar)) File::Delete(guardar);
			FrmCinematica^ intro = gcnew FrmCinematica(L"nivel1_nuevas\\intro_n1.gif", L"intro_n1_voz.wav", false);
			intro->ShowDialog();
			delete intro;
			if (this->IsDisposed) return;
			abrirPartida(false, 0);
		}

		System::Void btnNivel2_Click(System::Object^ sender, System::EventArgs^ e)
		{
			abrirPartida(false, 2);
		}

		System::Void btnNivel3_Click(System::Object^ sender, System::EventArgs^ e)
		{
			abrirPartida(false, 3);
		}

		System::Void btnContinuar_Click(System::Object^ sender, System::EventArgs^ e)
		{
			abrirPartida(true, 0);
		}

		String^ rutaProgreso()
		{
			return Path::Combine(Application::StartupPath, "datos", "progreso.txt");
		}

		String^ rutaRespaldo()
		{
			return Path::Combine(Application::StartupPath, "datos", "progreso_respaldo.txt");
		}

		void respaldarProgreso()
		{
			String^ carpeta = Path::Combine(Application::StartupPath, "datos");
			if (!Directory::Exists(carpeta)) Directory::CreateDirectory(carpeta);
			if (File::Exists(rutaRespaldo())) File::Delete(rutaRespaldo());
			if (File::Exists(rutaProgreso())) File::Copy(rutaProgreso(), rutaRespaldo());
			else File::WriteAllText(rutaRespaldo(), "");
		}

		void restaurarProgreso()
		{
			if (!File::Exists(rutaRespaldo())) return;
			if (File::ReadAllText(rutaRespaldo())->Length == 0)
			{
				if (File::Exists(rutaProgreso())) File::Delete(rutaProgreso());
			}
			else File::Copy(rutaRespaldo(), rutaProgreso(), true);
			File::Delete(rutaRespaldo());
		}

		void abrirPartida(bool continuar, int capitulo)
		{
			bool prueba = capitulo >= 2;
			if (prueba) respaldarProgreso();
			this->Hide();
			bool otra = true;
			while (otra && !this->IsDisposed)
			{
				FrmSprite::quiereRejuego = false;
				FrmSprite^ partida = gcnew FrmSprite(continuar, capitulo);
				partida->ShowDialog(this);
				otra = FrmSprite::quiereRejuego;
				delete partida;
				continuar = false;
				if (otra)
				{
					prueba = false;
					capitulo = 0;
					String^ guardar = Path::Combine(Application::StartupPath, "datos", "progreso.txt");
					if (File::Exists(guardar)) File::Delete(guardar);
					FrmCinematica^ intro = gcnew FrmCinematica(L"nivel1_nuevas\\intro_n1.gif", L"intro_n1_voz.wav", false);
					intro->ShowDialog();
					delete intro;
				}
			}
			if (prueba) restaurarProgreso();
			else if (File::Exists(rutaRespaldo())) File::Delete(rutaRespaldo());
			if (!this->IsDisposed)
			{
				this->Show();
				this->Activate();
			}
		}

		System::Void btnSalir_Click(System::Object^ sender, System::EventArgs^ e)
		{
			this->Close();
		}
	};
}
