#pragma once
#include "Sonido.h"

namespace RebelionGranja
{
	using namespace System;
	using namespace System::Windows::Forms;
	using namespace System::Drawing;
	using namespace System::Drawing::Imaging;
	using namespace System::IO;
	using namespace System::Diagnostics;

	// Muestra un GIF una sola vez, a pantalla completa y sin borde.
	// E, Enter o Espacio lo saltan.
	// ignorarHastaSoltar evita que la E del discurso cierre el final al instante.
	// El WAV y el primer cuadro arrancan juntos. Cada cuadro usa la pausa del GIF.
	// No se acelera ni se alarga: el final dura sus 24 s aunque la voz calle antes.
	public ref class FrmCinematica : public Form
	{
	public:
		FrmCinematica(String^ archivo, String^ audio, bool ignorarHastaSoltar)
		{
			this->archivo = archivo;
			this->audio = audio;
			this->ignorarHastaSoltar = ignorarHastaSoltar;
			mezclarConNivel = false;
			puedeSaltar = !ignorarHastaSoltar;
			sono = false;
			indice = 0;
			total = 0;
			imagen = nullptr;
			vocesN = 0;
			marcasVoz = gcnew cli::array<int>(6);
			rutasVoz = gcnew cli::array<String^>(6);
			hechasVoz = gcnew cli::array<bool>(6);
			marcaFx = -1;
			fxHecho = false;
			enPausa = false;
			reloj = gcnew Timer();
			reloj->Interval = 30;
			reloj->Tick += gcnew EventHandler(this, &FrmCinematica::reloj_Tick);

			this->Text = L"Rebelion en la granja";
			this->BackColor = Color::Black;
			this->FormBorderStyle = ::System::Windows::Forms::FormBorderStyle::None;
			this->StartPosition = FormStartPosition::Manual;
			this->MaximizedBounds = Screen::PrimaryScreen->Bounds;
			this->Bounds = Screen::PrimaryScreen->Bounds;
			this->WindowState = FormWindowState::Maximized;
			this->KeyPreview = true;
			this->DoubleBuffered = true;
			this->SetStyle(ControlStyles::AllPaintingInWmPaint | ControlStyles::UserPaint | ControlStyles::OptimizedDoubleBuffer | ControlStyles::ResizeRedraw, true);
			this->UpdateStyles();
			this->Load += gcnew EventHandler(this, &FrmCinematica::FrmCinematica_Load);
			this->Paint += gcnew PaintEventHandler(this, &FrmCinematica::FrmCinematica_Paint);
			this->KeyDown += gcnew KeyEventHandler(this, &FrmCinematica::FrmCinematica_KeyDown);
			this->KeyUp += gcnew KeyEventHandler(this, &FrmCinematica::FrmCinematica_KeyUp);
			this->Deactivate += gcnew EventHandler(this, &FrmCinematica::perderFoco);
			this->FormClosed += gcnew FormClosedEventHandler(this, &FrmCinematica::FrmCinematica_FormClosed);
		}

		void sobreMusicaDeNivel()
		{
			mezclarConNivel = true;
		}

		void agregarVoz(int milisegundos, String^ ruta)
		{
			if (vocesN >= 6 || ruta == nullptr) return;
			marcasVoz[vocesN] = milisegundos;
			rutasVoz[vocesN] = ruta;
			hechasVoz[vocesN] = false;
			vocesN++;
		}

		void agregarDisparo(int milisegundos)
		{
			marcaFx = milisegundos;
			fxHecho = false;
		}

		bool alistar()
		{
			if (imagen != nullptr) return total >= 1;
			String^ ruta = buscarRuta();
			if (ruta == nullptr) return false;
			imagen = Image::FromFile(ruta);
			total = imagen->GetFrameCount(FrameDimension::Time);
			if (total < 1) return false;
			indice = 0;
			arranco = false;
			armarEsperas();
			mostrarCuadro();
			return true;
		}

	protected:
		~FrmCinematica()
		{
			detener();
			if (reloj != nullptr) delete reloj;
			if (imagen != nullptr) delete imagen;
		}

	private:
		String^ archivo;
		String^ audio;
		bool ignorarHastaSoltar;
		bool mezclarConNivel;
		bool sono;
		bool arranco;
		int duracionTotal;
		Diagnostics::Stopwatch^ cronometro;
		cli::array<int>^ esperas;
		bool puedeSaltar;
		int indice;
		int total;
		Image^ imagen;
		Timer^ reloj;
		int vocesN;
		cli::array<int>^ marcasVoz;
		cli::array<String^>^ rutasVoz;
		cli::array<bool>^ hechasVoz;
		int marcaFx;
		bool fxHecho;
		bool enPausa;
		bool escAbajo = false;

		[System::Runtime::InteropServices::DllImport("user32.dll")]
		static short GetAsyncKeyState(int tecla);

		static bool esSalto(Keys tecla)
		{
			return tecla == Keys::E || tecla == Keys::Enter || tecla == Keys::Space
				|| tecla == Keys::D3 || tecla == Keys::NumPad3 || tecla == Keys::P;
		}

		static bool saltoPresionado()
		{
			return GetAsyncKeyState((int)Keys::E) < 0 || GetAsyncKeyState((int)Keys::Enter) < 0
				|| GetAsyncKeyState((int)Keys::Space) < 0 || GetAsyncKeyState((int)Keys::D3) < 0
				|| GetAsyncKeyState((int)Keys::NumPad3) < 0 || GetAsyncKeyState((int)Keys::P) < 0;
		}

		String^ buscarRuta()
		{
			String^ cine = Path::Combine(Application::StartupPath, "assets", "cinematicas", archivo);
			if (File::Exists(cine)) return cine;
			String^ directa = Path::Combine(Application::StartupPath, "assets", archivo);
			if (File::Exists(directa)) return directa;
			String^ relativa = Path::Combine("assets", archivo);
			if (File::Exists(relativa)) return relativa;
			return nullptr;
		}

		int tiempoCine()
		{
			return cronometro == nullptr ? 0 : (int)cronometro->ElapsedMilliseconds;
		}

		void soltarVoces()
		{
			if (cronometro == nullptr) return;
			int t = tiempoCine();
			for (int i = 0; i < vocesN; i++)
			{
				if (hechasVoz[i] || t < marcasVoz[i]) continue;
				hechasVoz[i] = true;
				Sonido::vozRuta(rutasVoz[i]);
				sono = true;
			}
			if (!fxHecho && marcaFx >= 0 && t >= marcaFx)
			{
				fxHecho = true;
				Sonido::efecto(L"fx_disparo.wav");
				sono = true;
			}
		}
		void detener()
		{
			if (reloj != nullptr) reloj->Stop();
			if (enPausa) { enPausa = false; Sonido::pausar(false); }
			if (sono)
			{
				if (mezclarConNivel) Sonido::cortarVoz();
				else Sonido::detener();
				sono = false;
			}
		}

		// Lee la pausa de cada cuadro. Esos milisegundos no se modifican.
		void armarEsperas()
		{
			esperas = gcnew cli::array<int>(total);
			duracionTotal = 0;
			cli::array<unsigned char>^ valor = nullptr;
			try
			{
				Imaging::PropertyItem^ item = imagen->GetPropertyItem(0x5100);
				valor = item->Value;
			}
			catch (Exception^) {}
			for (int i = 0; i < total; i++)
			{
				int ms = 100;
				if (valor != nullptr && (i * 4 + 4) <= valor->Length)
				{
					int cs = BitConverter::ToInt32(valor, i * 4);
					if (cs < 2) cs = 10;
					ms = cs * 10;
				}
				esperas[i] = ms;
				duracionTotal += ms;
			}
		}

		// El reloj del WAV elige el cuadro. Asi el final no se corta a los 15 s.
		void cuadroSegunReloj()
		{
			if (cronometro == nullptr || esperas == nullptr) return;
			int t = tiempoCine();
			if (t >= duracionTotal)
			{
				reloj->Stop();
				if (!this->IsDisposed) this->Close();
				return;
			}
			int acum = 0;
			int nuevo = total - 1;
			for (int i = 0; i < total; i++)
			{
				acum += esperas[i];
				if (t < acum)
				{
					nuevo = i;
					break;
				}
			}
			if (nuevo == indice) return;
			indice = nuevo;
			mostrarCuadro();
			this->Invalidate();
		}

		void mostrarCuadro()
		{
			if (imagen == nullptr || total < 1) return;
			int k = indice;
			if (k < 0) k = 0;
			if (k >= total) k = total - 1;
			imagen->SelectActiveFrame(FrameDimension::Time, k);
		}

		System::Void FrmCinematica_Load(System::Object^ sender, System::EventArgs^ e)
		{
			this->MaximizedBounds = Screen::PrimaryScreen->Bounds;
			this->Bounds = Screen::PrimaryScreen->Bounds;
			this->WindowState = FormWindowState::Maximized;
			if (!alistar())
			{
				this->Close();
				return;
			}
			puedeSaltar = !ignorarHastaSoltar || !saltoPresionado();
			this->Invalidate();
		}

		System::Void reloj_Tick(System::Object^ sender, System::EventArgs^ e)
		{
			if (imagen == nullptr || !arranco || enPausa) return;
			if (!puedeSaltar && !saltoPresionado()) puedeSaltar = true;
			soltarVoces();
			cuadroSegunReloj();
		}

		System::Void FrmCinematica_Paint(System::Object^ sender, PaintEventArgs^ e)
		{
			e->Graphics->Clear(Color::Black);
			if (imagen == nullptr) return;

			int ancho = this->ClientSize.Width;
			int alto = this->ClientSize.Height;
			if (ancho < 1 || alto < 1 || imagen->Width < 1 || imagen->Height < 1) return;

			float escala = (float)ancho / (float)imagen->Width;
			float escalaY = (float)alto / (float)imagen->Height;
			if (escalaY < escala) escala = escalaY;
			int w = (int)(imagen->Width * escala);
			int h = (int)(imagen->Height * escala);
			if (w < 1) w = 1;
			if (h < 1) h = 1;
			int x = (ancho - w) / 2;
			int y = (alto - h) / 2;
			e->Graphics->InterpolationMode = System::Drawing::Drawing2D::InterpolationMode::Bilinear;
			e->Graphics->PixelOffsetMode = System::Drawing::Drawing2D::PixelOffsetMode::HighQuality;
			e->Graphics->DrawImage(imagen, x, y, w, h);
			if (!arranco)
			{
				arranco = true;
				cronometro = Stopwatch::StartNew();
				if (!String::IsNullOrEmpty(audio))
				{
					if (mezclarConNivel) Sonido::vozSobreNivel(audio);
					else Sonido::unaVez(audio);
					sono = true;
				}
				soltarVoces();
				if (enPausa) { cronometro->Stop(); Sonido::pausar(true); }
				reloj->Start();
			}
			if (enPausa)
			{
				SolidBrush^ velo = gcnew SolidBrush(Color::FromArgb(165, 0, 0, 0));
				e->Graphics->FillRectangle(velo, 0, 0, ancho, alto);
				delete velo;
				StringFormat^ centrado = gcnew StringFormat();
				centrado->Alignment = StringAlignment::Center;
				e->Graphics->DrawString(L"PAUSA   ·   Esc para continuar", this->Font, Brushes::White,
					RectangleF(0, alto * 0.47f, (float)ancho, 50), centrado);
				delete centrado;
			}

		}

		System::Void FrmCinematica_KeyDown(System::Object^ sender, KeyEventArgs^ e)
		{
			if (e->KeyCode == Keys::Escape)
			{
				if (!escAbajo)
				{
					escAbajo = true;
					enPausa = !enPausa;
					if (cronometro != nullptr)
					{
						if (enPausa) cronometro->Stop();
						else cronometro->Start();
					}
					Sonido::pausar(enPausa);
					this->Invalidate();
				}
				e->SuppressKeyPress = true;
				return;
			}

			if (!puedeSaltar || enPausa) return;
			if (esSalto(e->KeyCode)) this->Close();
		}

		System::Void FrmCinematica_KeyUp(System::Object^ sender, KeyEventArgs^ e)
		{
			if (e->KeyCode == Keys::Escape) escAbajo = false;
			if (ignorarHastaSoltar && esSalto(e->KeyCode) && !saltoPresionado()) puedeSaltar = true;
		}

		void perderFoco(Object^, EventArgs^) { escAbajo = false; }

		System::Void FrmCinematica_FormClosed(System::Object^ sender, FormClosedEventArgs^ e)
		{
			detener();
		}
	};
}
