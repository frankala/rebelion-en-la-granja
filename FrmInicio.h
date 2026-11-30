#pragma once
#include "FrmSprite.h"
#include "FrmCinematica.h"
#include "FrmArchivos.h"
// SI TE PREGUNTAN: es el menu. main abre esta ventana, no el juego directo.
// Iniciar juego la esconde y abre FrmSprite con ShowDialog.
// Al cerrar el nivel vuelves aqui. Salir cierra el programa.
// Dibuja el fondo y el titulo del menu, sin iniciar una partida.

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
			archivos = gcnew ArchivosJuego(CarpetaArchivos());
			Shown += gcnew EventHandler(this, &FrmInicio::PrepararArchivos);
			actualizarContinuar();
		}

	private:
		void actualizarContinuar()
		{
			auto anterior = Controls[L"seguir"];
			if (File::Exists(rutaProgreso()) && anterior == nullptr)
			{
				Button^ seguir = gcnew Button();
				seguir->Name = L"seguir";
				seguir->Text = L"Continuar";
				seguir->Size = System::Drawing::Size(280, 48);
				seguir->FlatStyle = FlatStyle::Flat;
				seguir->BackColor = Color::FromArgb(92, 64, 36);
				seguir->ForeColor = Color::FromArgb(236, 226, 206);
				seguir->Cursor = Cursors::Hand;
				seguir->Click += gcnew EventHandler(this, &FrmInicio::btnContinuar_Click);
				this->Controls->Add(seguir);
			}
			else if (!File::Exists(rutaProgreso()) && anterior != nullptr)
			{
				Controls->Remove(anterior);
				delete anterior;
			}
			acomodar();
		}

	protected:
		~FrmInicio()
		{
			if (fondoInicio != nullptr) delete fondoInicio;
			if (fuenteBoton != nullptr) delete fuenteBoton;
			if (components) delete components;
		}

	private:
		System::ComponentModel::IContainer^ components;
		Button^ btnIniciar;
		Button^ btnNivel2;
		Button^ btnNivel3;
		Button^ btnCreditos;
		Button^ btnSalir;
		Button^ btnOpciones;
		Button^ btnPuntajes;
		ArchivosJuego^ archivos;
		Bitmap^ fondoInicio;
		Drawing::Font^ fuenteBoton;

		static String^ CarpetaArchivos()
		{
			auto ejecutable = gcnew DirectoryInfo(Application::StartupPath);
			auto arquitectura = ejecutable->Parent;
			if (arquitectura != nullptr && arquitectura->Parent != nullptr &&
				arquitectura->Name->Equals(L"x64", StringComparison::OrdinalIgnoreCase) &&
				File::Exists(Path::Combine(arquitectura->Parent->FullName, L"RebelionGranja.vcxproj")))
				return Path::Combine(arquitectura->Parent->FullName, L"FILES");
			return Path::Combine(ejecutable->FullName, L"FILES");
		}

		void AvisarArchivo(String^ archivo, Exception^ ex)
		{
			MessageBox::Show(this, ex->Message, L"Error en " + archivo, MessageBoxButtons::OK, MessageBoxIcon::Error);
		}

		void LeerParametros(bool reescribir)
		{
			try { ParametrosJuego::Actual = archivos->CargarParametros(reescribir); }
			catch (Exception^ ex)
			{
				if (ParametrosJuego::Actual == nullptr) ParametrosJuego::Actual = gcnew ParametrosJuego();
				AvisarArchivo(L"PARAMETERS.txt", ex);
			}
		}

		void PrepararArchivos(Object^, EventArgs^)
		{
			LeerParametros(true);
			try { archivos->Puntajes(true, nullptr); }
			catch (Exception^ ex) { AvisarArchivo(L"SCORES.bin", ex); }
		}

		void MostrarPuntajes(RegistroPuntaje^ partida)
		{
			try
			{
				auto lista = archivos->Puntajes(false, partida);
				auto ventana = gcnew FrmPuntajes(lista, partida);
				try { ventana->ShowDialog(this); }
				finally { delete ventana; }
			}
			catch (Exception^ ex) { AvisarArchivo(L"SCORES.bin", ex); }
		}

		void AbrirPuntajes(Object^, EventArgs^) { MostrarPuntajes(nullptr); }

		void AbrirOpciones(Object^, EventArgs^)
		{
			LeerParametros(false);
			auto ventana = gcnew FrmOpcionesJuego(archivos);
			try { ventana->ShowDialog(this); }
			finally { delete ventana; }
		}

		Button^ BotonSecundario(String^ texto, EventHandler^ accion)
		{
			auto boton = gcnew Button();
			boton->Text = texto;
			boton->FlatStyle = FlatStyle::Flat;
			boton->BackColor = Color::FromArgb(72, 52, 40);
			boton->ForeColor = Color::FromArgb(236, 226, 206);
			boton->Cursor = Cursors::Hand;
			boton->Click += accion;
			return boton;
		}

		void InitializeComponent(void)
		{
			this->components = gcnew System::ComponentModel::Container();
			this->btnIniciar = gcnew Button();
			this->btnNivel2 = gcnew Button();
			this->btnNivel3 = gcnew Button();
			this->btnCreditos = gcnew Button();
			this->btnSalir = gcnew Button();
			btnOpciones = BotonSecundario(L"Configuración", gcnew EventHandler(this, &FrmInicio::AbrirOpciones));
			btnPuntajes = BotonSecundario(L"Puntajes", gcnew EventHandler(this, &FrmInicio::AbrirPuntajes));
			String^ rutaFondo = Path::Combine(Application::StartupPath, L"assets", L"menu", L"fondo_inicio.png");
			if (File::Exists(rutaFondo))
			{
				Image^ original = nullptr;
				try
				{
					original = Image::FromFile(rutaFondo);
					fondoInicio = gcnew Bitmap(original);
				}
				catch (Exception^)
				{
					fondoInicio = nullptr;
				}
				finally
				{
					if (original != nullptr) delete original;
				}
			}

			this->btnIniciar->Name = L"n1";
			this->btnIniciar->Text = L"Nivel 1";
			this->btnIniciar->Size = System::Drawing::Size(280, 48);
			this->btnIniciar->Location = System::Drawing::Point(0, 0);
			this->btnIniciar->FlatStyle = FlatStyle::Flat;
			this->btnIniciar->BackColor = Color::FromArgb(214, 168, 72);
			this->btnIniciar->ForeColor = Color::FromArgb(32, 24, 18);
			this->btnIniciar->Cursor = Cursors::Hand;
			this->btnIniciar->Click += gcnew EventHandler(this, &FrmInicio::btnIniciar_Click);

			this->btnNivel2->Name = L"n2";
			this->btnNivel2->Text = L"Nivel 2";
			this->btnNivel2->Size = System::Drawing::Size(280, 48);
			this->btnNivel2->FlatStyle = FlatStyle::Flat;
			this->btnNivel2->BackColor = Color::FromArgb(92, 64, 36);
			this->btnNivel2->ForeColor = Color::FromArgb(236, 226, 206);
			this->btnNivel2->Cursor = Cursors::Hand;
			this->btnNivel2->Click += gcnew EventHandler(this, &FrmInicio::btnNivel2_Click);

			this->btnNivel3->Name = L"n3";
			this->btnNivel3->Text = L"Nivel 3";
			this->btnNivel3->Size = System::Drawing::Size(280, 48);
			this->btnNivel3->FlatStyle = FlatStyle::Flat;
			this->btnNivel3->BackColor = Color::FromArgb(72, 52, 40);
			this->btnNivel3->ForeColor = Color::FromArgb(236, 226, 206);
			this->btnNivel3->Cursor = Cursors::Hand;
			this->btnNivel3->Click += gcnew EventHandler(this, &FrmInicio::btnNivel3_Click);

			this->btnCreditos->Name = L"creditos";
			this->btnCreditos->Text = L"Cr\u00e9ditos";
			this->btnCreditos->FlatStyle = FlatStyle::Flat;
			this->btnCreditos->BackColor = Color::FromArgb(72, 52, 40);
			this->btnCreditos->ForeColor = Color::FromArgb(236, 226, 206);
			this->btnCreditos->Cursor = Cursors::Hand;
			this->btnCreditos->Click += gcnew EventHandler(this, &FrmInicio::btnCreditos_Click);

			this->btnSalir->Name = L"salir";
			this->btnSalir->Text = L"Salir";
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
			this->Controls->Add(this->btnCreditos);
			this->Controls->Add(btnOpciones);
			this->Controls->Add(btnPuntajes);
			this->Controls->Add(this->btnSalir);
			this->FormBorderStyle = System::Windows::Forms::FormBorderStyle::None;
			this->StartPosition = System::Windows::Forms::FormStartPosition::Manual;
			this->MaximizedBounds = Screen::PrimaryScreen->Bounds;
			this->Bounds = Screen::PrimaryScreen->Bounds;
			this->WindowState = System::Windows::Forms::FormWindowState::Maximized;
			this->BackColor = Color::FromArgb(28, 22, 18);
			this->Text = L"Rebeli\u00f3n en la granja";
			this->DoubleBuffered = true;
			this->Paint += gcnew PaintEventHandler(this, &FrmInicio::FrmInicio_Paint);
			this->Resize += gcnew EventHandler(this, &FrmInicio::FrmInicio_Resize);
			acomodar();
		}

		float escalaMenu()
		{
			return Math::Min(ClientSize.Width / 1280.0f, ClientSize.Height / 720.0f);
		}

		float margenMenu()
		{
			return ClientSize.Width * 0.072f;
		}

		float arribaMenu(float escala)
		{
			int cantidad = Controls[L"seguir"] == nullptr ? 7 : 8;
			float altoContenido = (246 + cantidad * 43 + (cantidad - 1) * 10) * escala;
			return (ClientSize.Height - altoContenido) / 2;
		}

		void acomodar()
		{
			float escala = escalaMenu();
			if (escala <= 0) return;
			float tamFuente = 18 * escala;
			Drawing::Font^ anterior = nullptr;
			if (fuenteBoton == nullptr || Math::Abs(fuenteBoton->Size - tamFuente) > 0.1f)
			{
				anterior = fuenteBoton;
				fuenteBoton = gcnew Drawing::Font(L"Georgia", tamFuente, FontStyle::Bold, GraphicsUnit::Pixel);
			}
			int x = (int)margenMenu();
			float y = arribaMenu(escala) + 246 * escala;
			int orden = 0;
			for each (Control^ boton in gcnew cli::array<Control^>{ btnIniciar, btnNivel2, btnNivel3, Controls[L"seguir"],
				btnPuntajes, btnOpciones, btnCreditos, btnSalir })
			{
				if (boton == nullptr) continue;
				boton->Font = fuenteBoton;
				boton->SetBounds(x, (int)y, (int)(246 * escala), (int)(43 * escala));
				boton->TabIndex = orden++;
				y += 53 * escala;
			}
			if (anterior != nullptr) delete anterior;
		}

		System::Void FrmInicio_Resize(System::Object^ sender, System::EventArgs^ e)
		{
			acomodar();
			this->Invalidate();
		}

		void pintarFondo(Graphics^ g)
		{
			int w = ClientSize.Width;
			int h = ClientSize.Height;
			if (fondoInicio != nullptr)
			{
				float escala = Math::Max(w / (float)fondoInicio->Width, h / (float)fondoInicio->Height);
				float ancho = fondoInicio->Width * escala;
				float alto = fondoInicio->Height * escala;
				g->InterpolationMode = Drawing2D::InterpolationMode::HighQualityBicubic;
				g->DrawImage(fondoInicio, RectangleF((w - ancho) * 0.78f, (h - alto) / 2, ancho, alto));
			}
			System::Drawing::Rectangle zona(0, 0, Math::Max(1, w * 3 / 5), h);
			Drawing2D::LinearGradientBrush^ sombra = gcnew Drawing2D::LinearGradientBrush(
				zona, Color::FromArgb(126, 12, 11, 13), Color::FromArgb(0, 12, 11, 13), Drawing2D::LinearGradientMode::Horizontal);
			g->FillRectangle(sombra, zona);
			delete sombra;
		}

		System::Void FrmInicio_Paint(System::Object^ sender, PaintEventArgs^ e)
		{
			float escala = escalaMenu();
			if (escala <= 0) return;
			Graphics^ g = e->Graphics;
			pintarFondo(g);
			g->TextRenderingHint = System::Drawing::Text::TextRenderingHint::AntiAliasGridFit;
			Drawing::Font^ titulo = gcnew Drawing::Font(L"Georgia", 60 * escala, FontStyle::Bold, GraphicsUnit::Pixel);
			Drawing::Font^ segundaLinea = gcnew Drawing::Font(L"Georgia", 36 * escala, FontStyle::Bold, GraphicsUnit::Pixel);
			Drawing::Font^ cuerpo = gcnew Drawing::Font(L"Georgia", 16 * escala, FontStyle::Regular, GraphicsUnit::Pixel);
			SolidBrush^ oro = gcnew SolidBrush(Color::FromArgb(240, 192, 101));
			SolidBrush^ crema = gcnew SolidBrush(Color::FromArgb(249, 237, 215));
			Pen^ linea = gcnew Pen(Color::FromArgb(188, 146, 76), Math::Max(escala, 1.0f));

			float x = margenMenu();
			float y = arribaMenu(escala);
			g->DrawString(L"REBELI\u00d3N", titulo, oro, x - 10 * escala, y);
			g->DrawString(L"EN LA GRANJA", segundaLinea, crema, x - 6 * escala, y + 65 * escala);
			g->DrawLine(linea, x, y + 114 * escala, x + 78 * escala, y + 114 * escala);
			g->DrawString(L"Granja Manor, Inglaterra", cuerpo, oro, x - 3 * escala, y + 127 * escala);
			g->DrawString(L"Jones se lleva el grano, los huevos y la leche.", cuerpo, crema, x - 3 * escala, y + 165 * escala);
			g->DrawString(L"Al amanecer una carreta se llevar\u00e1 a los marcados.", cuerpo, crema, x - 3 * escala, y + 185 * escala);
			g->DrawString(L"Esta noche los animales todav\u00eda est\u00e1n encerrados.", cuerpo, crema, x - 3 * escala, y + 205 * escala);

			delete titulo;
			delete segundaLinea;
			delete cuerpo;
			delete oro;
			delete crema;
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
			LeerParametros(false);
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
				RegistroPuntaje^ resultado = partida->Resultado();
				delete partida;
				if (resultado != nullptr) MostrarPuntajes(resultado);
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
				actualizarContinuar();
				this->Show();
				this->Activate();
			}
		}

		Form^ crearCreditos()
		{
			Form^ ventana = gcnew Form();
			ventana->Name = L"creditos";
			ventana->Text = L"Cr\u00e9ditos";
			ventana->ClientSize = System::Drawing::Size(580, 442);
			ventana->StartPosition = FormStartPosition::CenterParent;
			ventana->FormBorderStyle = System::Windows::Forms::FormBorderStyle::FixedDialog;
			ventana->ShowInTaskbar = false;
			ventana->MaximizeBox = false;
			ventana->MinimizeBox = false;
			ventana->BackColor = Color::FromArgb(36, 27, 23);
			ventana->ForeColor = Color::FromArgb(249, 237, 215);
			ventana->Font = gcnew Drawing::Font(L"Georgia", 12);

			Color oro = Color::FromArgb(240, 192, 101);
			Drawing::Font^ titulo = gcnew Drawing::Font(L"Georgia", 26, FontStyle::Bold);
			Drawing::Font^ subtitulo = gcnew Drawing::Font(L"Georgia", 14, FontStyle::Bold);
			agregarTextoCreditos(ventana, L"Cr\u00e9ditos", titulo, oro, 34, 24);
			agregarTextoCreditos(ventana, L"Integrantes del grupo", subtitulo, oro, 34, 92);
			agregarTextoCreditos(ventana,
				L"Rodrigo Miguel Cahuana Cuti\nJose Carlos Vicuna Ara\nFrank Alonzo Alania Rodsriguez",
				ventana->Font, ventana->ForeColor, 34, 124);
			agregarTextoCreditos(ventana, L"Herramientas de IA usadas", subtitulo, oro, 34, 211);
			agregarTextoCreditos(ventana,
				L"Gemini\nChatGPT\nElevenLabs\nCursor",
				ventana->Font, ventana->ForeColor, 34, 245);
			agregarTextoCreditos(ventana,
				L"Generaci\u00f3n de ideas preliminares\nGeneraci\u00f3n de im\u00e1genes y GIF\nGeneraci\u00f3n de audios\nApoyo en la programaci\u00f3n del juego",
				ventana->Font, ventana->ForeColor, 152, 245);

			Button^ volver = gcnew Button();
			volver->Name = L"volver";
			volver->Text = L"Volver";
			volver->SetBounds(34, 369, 155, 42);
			volver->FlatStyle = FlatStyle::Flat;
			volver->BackColor = Color::FromArgb(214, 168, 72);
			volver->ForeColor = Color::FromArgb(32, 24, 18);
			volver->Cursor = Cursors::Hand;
			volver->DialogResult = System::Windows::Forms::DialogResult::Cancel;
			ventana->Controls->Add(volver);
			ventana->CancelButton = volver;
			ventana->AcceptButton = volver;
			return ventana;
		}

		void agregarTextoCreditos(Form^ ventana, String^ texto, Drawing::Font^ fuente, Color color, int x, int y)
		{
			Label^ etiqueta = gcnew Label();
			etiqueta->UseMnemonic = false;
			etiqueta->AutoSize = true;
			etiqueta->Text = texto;
			etiqueta->Font = fuente;
			etiqueta->ForeColor = color;
			etiqueta->Location = System::Drawing::Point(x, y);
			ventana->Controls->Add(etiqueta);
		}

		System::Void btnCreditos_Click(System::Object^ sender, System::EventArgs^ e)
		{
			Form^ ventana = crearCreditos();
			try { ventana->ShowDialog(this); }
			finally { delete ventana; }
		}

		System::Void btnSalir_Click(System::Object^ sender, System::EventArgs^ e)
		{
			this->Close();
		}
	};
}
