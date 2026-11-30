#pragma once
#include "Juego.h"
#include "FrmCinematica.h"
#include "SigiloIntegrado.h"
#include <cstring>
// SI TE PREGUNTAN: es la ventana del nivel. Load carga los PNG y hace new Juego.
// El timer va a 8 ms, pero Juego solo avanza la logica cada 30.
// KeyDown guarda la flecha. E llama juego->interactuar.
// Al pulsar E junto al atril, una cinemática reproduce todo el discurso y después la despedida.
// La musica del nivel arranca en Load. En el dialogo baja, sin saltar de segundo.
// El discurso y la despedida usan sus WAV sincronizados con los GIF nuevos.
// dibujarJuego usa BufferedGraphics para que no parpadee.
// F1 es el debug de choques. F2 es el editor de piezas.
#include <msclr/marshal_cppstd.h>

namespace RebelionGranja
{
	using namespace System;
	using namespace System::ComponentModel;
	using namespace System::Windows::Forms;
	using namespace System::Drawing;
	using namespace System::IO;
	using namespace System::Runtime::InteropServices;

	public ref class FrmSprite : public Form
	{
	public:
		static bool quiereRejuego = false;
		RegistroPuntaje^ Resultado()
		{
			if (juego == nullptr || !juego->getListo() || finalYaGuardado) return nullptr;
			puntosMaximos = Math::Max(puntosMaximos, juego->puntosHistoria());
			int descuento = capituloInicio == 2 ? 100 : capituloInicio == 3 ? 300 : 0;
			auto fila = gcnew RegistroPuntaje();
			fila->Jugador = ParametrosJuego::Actual == nullptr ? L"Jugador" : ParametrosJuego::Actual->Jugador;
			fila->Puntos = Math::Max(0, puntosMaximos - descuento);
			fila->Capitulo = Math::Max(capituloMaximo, juego->capituloDelPuntaje());
			fila->FechaUtc = DateTime::UtcNow;
			fila->Resultado = juego->terminoCampania() ? ResultadoPartida::Completada :
				(juego->getDerrota() || derrotaIntegrada) ? ResultadoPartida::Derrota :
				capituloInicio == 2 && juego->terminoNivelDos() ? ResultadoPartida::Capitulo : ResultadoPartida::Salida;
			return fila;
		}
		FrmSprite(bool continuar, int capitulo)
		{
			InitializeComponent();
			continuarPartida = continuar;
			capituloInicio = capitulo;
			juego = nullptr;
			teclaPresionada = Ninguno;
			cerrado = false;
			bufferPantalla = nullptr;
			bufferAncho = 0;
			bufferAlto = 0;
			relojAnterior = 0;
			relojHud = 0;
			relojFino = false;
			relojFinoMs = System::Diagnostics::Stopwatch::StartNew();
			discurso = false;
			discursoFinal = false;
			avanceListo = true;
			frase = 0;
			letras = 0;
			boca = 0;
			acumLetra = 0;
			frases = nullptr;
			voces = nullptr;
			fuenteNombre = nullptr;
			fuenteHabla = nullptr;
			fuentePie = nullptr;
			fuenteHud = nullptr;
			avisoTexto = L"";
			linea = L"";
			historiaHecha = false;
			pausa = false;
			espacioAbajo = false;
			ignorarPHastaSoltar = false;
			pAbajo = false;
			creditosListos = false;
			avisoMs = 0;
		}

	protected:
		~FrmSprite()
		{
			if (relojFino) timeEndPeriod(1);
			if (bufferPantalla != nullptr) delete bufferPantalla;
			if (components) delete components;
			if (juego != nullptr) delete juego;
		}

	private:
		Panel^ pnlSprite;
		System::Windows::Forms::Timer^ timer1;
		System::ComponentModel::IContainer^ components;
		BufferedGraphics^ bufferPantalla;
		int bufferAncho;
		int bufferAlto;
		long long relojAnterior;
		int relojHud;
		bool relojFino;
		System::Diagnostics::Stopwatch^ relojFinoMs;

		[DllImport("winmm.dll")]
		static void timeBeginPeriod(unsigned int periodo);

		[DllImport("winmm.dll")]
		static void timeEndPeriod(unsigned int periodo);

		Bitmap^ fondoCorrales;
		Bitmap^ fondoAltillo;
		Bitmap^ fondoPodio;
		Bitmap^ paja;
		Bitmap^ cercaH;
		Bitmap^ cercaL;
		Bitmap^ portonCerrado;
		Bitmap^ portonAbierto;
		Bitmap^ escondite;
		Bitmap^ banco;
		Bitmap^ tarima;
		Bitmap^ imgCerdo;
		Bitmap^ boxer;
		Bitmap^ oveja;
		Bitmap^ vaca;
		Bitmap^ gallina;
		Bitmap^ viejo;
		Bitmap^ imgCuervo;
		Bitmap^ imgRatas;

		Juego* juego;
		Direccion teclaPresionada;
		bool cerrado;
		bool discurso;
		bool discursoFinal;
		bool avanceListo;
		int frase;
		int letras;
		int boca;
		cli::array<String^>^ frases;
		cli::array<int>^ voces;
		Drawing::Font^ fuenteNombre;
		Drawing::Font^ fuenteHabla;
		Drawing::Font^ fuentePie;
		Drawing::Font^ fuenteHud;
		String^ avisoTexto;
		String^ linea;
		bool continuarPartida;
		int capituloInicio;
		bool historiaHecha;
		bool pausa;
		bool transicion = false;
		bool primerCuadro = true;
		bool escAbajo = false;
		bool creditosListos;
		bool espacioAbajo;
		bool interaccionAbajo = false;
		bool ignorarPHastaSoltar;
		bool pAbajo;
		System::Drawing::Rectangle zonaMenu;
		System::Drawing::Rectangle zonaRejuego;
		int avisoMs;
		int acumLetra;
		int puntosMaximos;
		int capituloMaximo=1;
		bool finalYaGuardado;
		bool derrotaIntegrada;
		DialogoVnai^ dialogoIA;
		BackgroundWorker^ trabajadorIA;
		String^ respuestaEnConsulta;
		String^ clasificacionLista;
		bool consultaTerminada;
		String^ estadoDialogo = L"Modo local · configura VNAI Pro";

		void EnviarRespuesta()
		{
			if (respuestaEnConsulta != nullptr || juego->animalDeLaRespuesta() < 0) return;
			String^ texto = linea == nullptr ? String::Empty : linea->Trim();
			if (texto->Length == 0) return;
			int grupo = juego->animalDeLaRespuesta();
			String^ tipo = nullptr;
			respuestaEnConsulta = texto;
			if (dialogoIA == nullptr || !dialogoIA->Consultar(texto, grupo, tipo))
			{
				AplicarRespuesta(tipo);
				return;
			}
			estadoDialogo = dialogoIA->Estado;
			consultaTerminada = false;
			trabajadorIA->RunWorkerAsync(gcnew Tuple<String^, int>(texto, grupo));
		}

		void ConsultarRespuesta(Object^, DoWorkEventArgs^ e)
		{
			auto consulta = safe_cast<Tuple<String^, int>^>(e->Argument);
			e->Result = dialogoIA->Evaluar(consulta->Item1, consulta->Item2);
		}

		void TerminoConsulta(Object^, RunWorkerCompletedEventArgs^ e)
		{
			if (cerrado || IsDisposed) return;
			clasificacionLista = e->Error == nullptr && !e->Cancelled ? dynamic_cast<String^>(e->Result) : nullptr;
			consultaTerminada = true;
			if (!pausa) AplicarRespuesta(clasificacionLista);
		}

		void AplicarRespuesta(String^ tipo)
		{
			if (respuestaEnConsulta == nullptr) return;
			String^ respuesta = respuestaEnConsulta;
			if (dialogoIA != nullptr) estadoDialogo = dialogoIA->Estado;
			juego->responder(msclr::interop::marshal_as<std::string>(respuesta),
				tipo == nullptr ? std::string() : msclr::interop::marshal_as<std::string>(tipo));
			linea = L"";
			respuestaEnConsulta = clasificacionLista = nullptr;
			consultaTerminada = false;
		}

		bool yaPantallaCompleta()
		{
			return this->FormBorderStyle == System::Windows::Forms::FormBorderStyle::None
				&& this->WindowState == FormWindowState::Maximized;
		}

		void cubrirPantalla()
		{
			if (yaPantallaCompleta()) return;
			System::Drawing::Rectangle zona = Screen::PrimaryScreen->Bounds;
			this->FormBorderStyle = System::Windows::Forms::FormBorderStyle::None;
			this->StartPosition = FormStartPosition::Manual;
			this->MaximizedBounds = zona;
			this->Bounds = zona;
			this->WindowState = FormWindowState::Maximized;
		}

#pragma region Windows Form Designer generated code
		void InitializeComponent(void)
		{
			this->components = gcnew System::ComponentModel::Container();
			this->pnlSprite = gcnew Panel();
			this->timer1 = gcnew System::Windows::Forms::Timer(this->components);

			this->pnlSprite->Dock = DockStyle::Fill;
			this->pnlSprite->TabStop = false;
			this->pnlSprite->BackColor = Color::Black;
			this->pnlSprite->Paint += gcnew PaintEventHandler(this, &FrmSprite::pnlSprite_Paint);
			this->pnlSprite->MouseDown += gcnew MouseEventHandler(this, &FrmSprite::pnlSprite_MouseDown);
			this->pnlSprite->MouseMove += gcnew MouseEventHandler(this, &FrmSprite::pnlSprite_MouseMove);
			this->pnlSprite->MouseUp += gcnew MouseEventHandler(this, &FrmSprite::pnlSprite_MouseUp);

			this->timer1->Interval = 8;
			this->timer1->Enabled = false;
			this->timer1->Tick += gcnew EventHandler(this, &FrmSprite::timer1_Tick);

			this->Controls->Add(this->pnlSprite);
			this->KeyPreview = true;
			this->FormBorderStyle = System::Windows::Forms::FormBorderStyle::None;
			this->StartPosition = FormStartPosition::Manual;
			this->MaximizedBounds = Screen::PrimaryScreen->Bounds;
			this->Bounds = Screen::PrimaryScreen->Bounds;
			this->WindowState = FormWindowState::Maximized;
			this->BackColor = Color::Black;
			this->Text = L"Rebelion en la granja";
			this->Load += gcnew EventHandler(this, &FrmSprite::FrmSprite_Load);
			this->KeyDown += gcnew KeyEventHandler(this, &FrmSprite::FrmSprite_KeyDown);
			this->KeyPress += gcnew KeyPressEventHandler(this, &FrmSprite::FrmSprite_KeyPress);
			this->KeyUp += gcnew KeyEventHandler(this, &FrmSprite::FrmSprite_KeyUp);
			this->Deactivate += gcnew EventHandler(this, &FrmSprite::FrmSprite_Deactivate);
			this->FormClosed += gcnew FormClosedEventHandler(this, &FrmSprite::FrmSprite_FormClosed);
		}
#pragma endregion

		Bitmap^ cargarAtlas(String^ nombre)
		{
			String^ ruta = Path::Combine(Application::StartupPath, "assets", "animaciones", nombre);
			if (!File::Exists(ruta)) ruta = Path::Combine("assets", "animaciones", nombre);
			if (!File::Exists(ruta)) return nullptr;
			return gcnew Bitmap(ruta);
		}

		Bitmap^ cargarImagen(String^ nombre)
		{
			String^ ruta = Path::Combine(Application::StartupPath, "assets", nombre);
			if (!File::Exists(ruta)) ruta = Path::Combine("assets", nombre);
			return gcnew Bitmap(ruta);
		}

		String^ ATexto(const std::string& s)
		{
			return gcnew String(s.c_str());
		}

		void dibujarHud(Graphics^ g, int ancho, int alto)
		{
			if (juego == nullptr || juego->enCasaJones()) return;
			if (fuenteHud == nullptr) fuenteHud = gcnew Drawing::Font(L"Georgia", 13, FontStyle::Bold);

			int cajaAlto = 118;
			if (avisoMs > 0) cajaAlto = 156;
			if (16 + cajaAlto > alto - 220) cajaAlto = alto - 236;
			if (cajaAlto < 70) cajaAlto = 70;

			SolidBrush^ panel = gcnew SolidBrush(Color::FromArgb(150, 18, 14, 12));
			Pen^ borde = gcnew Pen(Color::FromArgb(180, 214, 168, 72), 1);
			SolidBrush^ crema = gcnew SolidBrush(Color::FromArgb(236, 226, 206));
			SolidBrush^ oro = gcnew SolidBrush(Color::FromArgb(232, 190, 96));
			g->FillRectangle(panel, 16, 16, 560, cajaAlto);
			g->DrawRectangle(borde, 16, 16, 560, cajaAlto);

			String^ linea1 = "Llaves: " + juego->getTotalLlaves() + "/5";
			String^ linea2 = "Corrales: " + juego->getCorralesLiberados() + "/5";
			String^ linea3 = "Reunidos: " + juego->getTotalLlegaron() + "/" + juego->getTotalAnimales();
			if (juego->getFase() == 1)
			{
				linea1 = "Convencidos: " + juego->getConvencidos() + "/4   ·   Fácil";
				linea2 = "Escribe y pulsa Enter";
				linea3 = estadoDialogo;
			}
			if (juego->getFase() == 2 && juego->esMapaNuevo())
			{
				if (juego->enGranjaAnimal())
				{
					linea1 = "Bola de Nieve";
					linea2 = "Mandamientos " + juego->getPanelRegla() + "/" + juego->getTotalMandamientos();
					linea3 = juego->getPanelRegla() < juego->getTotalMandamientos() ? L"E para escribir y escuchar" : L"E en la salida";
				}
				else if (juego->enCorredorFinal())
				{
					linea1 = L"Vida " + juego->getVidaJugador() + L"/5";
					linea2 = L"Napole\u00f3n " + juego->getVidaJefe() + L"/3";
					linea3 = juego->tienePildoraActiva() ? L"Mant\u00e9n Q para embestir (2 s)" : L"E para tomar la p\u00edldora";
				}
				else if (juego->enGranjaLibre())
				{
					linea1 = L"Bola de Nieve";
					linea2 = L"";
					linea3 = L"Camina hacia el cuervo.";
				}
				else if (juego->enExilio())
				{
					linea1 = L"Bola de Nieve";
					linea2 = L"";
					linea3 = L"Camina hasta el farol.";
				}
				else
				{
					linea1 = "Vida " + juego->getVidaJugador();
					linea2 = juego->jefeVisible() ? ("Napoleon " + juego->getVidaJefe() + "/5") : ("Herraduras " + juego->getHerraduras() + "   Vida " + juego->getVidaJugador());
					linea3 = "E mira   Espacio ataca   Q embiste";
				}
			}
			else if (juego->getFase() == 2) { linea1 = "Cabana"; linea2 = "Vida " + juego->getSalud() + "/5"; linea3 = "Herraduras " + juego->getHerraduras(); }
			if (juego->getFase() == 3) { linea1 = "Duelo por las llaves"; linea2 = "Vida " + juego->getSalud() + "/5"; linea3 = "Herraduras " + juego->getHerraduras(); }
			if (juego->getFase() == 4) { linea1 = "La granja de quien"; linea2 = "Jones ya no esta"; linea3 = "Napoleon se queda las llaves"; }
			g->DrawString(linea1, fuenteHud, oro, 28.0f, 24.0f);
			g->DrawString(linea2, fuenteHud, oro, 168.0f, 24.0f);
			g->DrawString(linea3, fuenteHud, crema, 28.0f, 50.0f);
			if (juego->enCorredorFinal() && juego->progresoCargaFinal() > 0)
			{
				g->DrawRectangle(borde, 360, 55, 152, 11);
				g->FillRectangle(oro, 362, 57, juego->progresoCargaFinal() * 148 / 100, 8);
			}

			String^ pista = ATexto(juego->getContexto());
			RectangleF zona(28.0f, 76.0f, 530.0f, 36.0f);
			g->DrawString(pista, fuenteHud, crema, zona);
			if (avisoMs > 0 && avisoTexto != nullptr && avisoTexto->Length > 0)
			{
				RectangleF zonaAviso(28.0f, 112.0f, juego->enGranjaAnimal() ? 530.0f : 400.0f, 42.0f);
				g->DrawString(avisoTexto, fuenteHud, oro, zonaAviso);
			}

			delete panel;
			delete borde;
			delete crema;
			delete oro;
		}

		void dibujarJuego()
		{
			if (juego == nullptr) return;
			if (transicion || primerCuadro)
			{
				Graphics^ canvas = pnlSprite->CreateGraphics();
				canvas->Clear(Color::Black);
				delete canvas;
				return;
			}
			int ancho = pnlSprite->Width;
			int alto = pnlSprite->Height;
			if (ancho <= 0 || alto <= 0) return;

			if (bufferPantalla == nullptr || bufferAncho != ancho || bufferAlto != alto)
			{
				if (bufferPantalla != nullptr) delete bufferPantalla;
				Graphics^ medida = pnlSprite->CreateGraphics();
				bufferPantalla = BufferedGraphicsManager::Current->Allocate(medida, pnlSprite->ClientRectangle);
				delete medida;
				bufferAncho = ancho;
				bufferAlto = alto;
			}

			Graphics^ g = bufferPantalla->Graphics;
			g->Clear(Color::Black);
			juego->dibujar(g, ancho, alto);

			float fundido = juego->getFundido();
			if (fundido > 0)
			{
				int alpha = (int)(fundido * 200.0f);
				if (alpha > 255) alpha = 255;
				SolidBrush^ negro = gcnew SolidBrush(Color::FromArgb(alpha, 0, 0, 0));
				g->FillRectangle(negro, 0, 0, ancho, alto);
				delete negro;
			}

			if (juego->getDerrota())
			{
				String^ causa = L"Caíste antes de llegar a un refugio.";
				Color tono = Color::FromArgb(34, 17, 14);
				switch (juego->getCausaCaida())
				{
				case CausaCaida::Botella: causa = L"Los hombres de Jones derribaron a Boxer."; break;
				case CausaCaida::Jones: causa = L"Jones alcanzó a Boxer con la escopeta."; break;
				case CausaCaida::Perros: causa = L"Los perros alcanzaron a Bola de Nieve."; tono = Color::FromArgb(16, 23, 27); break;
				case CausaCaida::Napoleon: causa = L"Napoleón disparó contra Bola de Nieve."; tono = Color::FromArgb(16, 23, 27); break;
				}
				dibujarDerrota(g, ancho, alto, causa, tono);
			}
			else
			{
				dibujarHud(g, ancho, alto);
				if (discurso) dibujarDiscurso(g, ancho, alto);
				if (juego->getEsperaTexto()) dibujarLinea(g, ancho, alto);
				if (juego->enCreditos()) dibujarCreditos(g, ancho, alto);
			}
			if (pausa)
			{
				SolidBrush^ sombraPausa = gcnew SolidBrush(Color::FromArgb(170, 8, 7, 6));
				g->FillRectangle(sombraPausa, 0, 0, ancho, alto);
				delete sombraPausa;
				System::Drawing::StringFormat^ centrado = gcnew System::Drawing::StringFormat();
				centrado->Alignment = System::Drawing::StringAlignment::Center;
				g->DrawString(L"PAUSA", this->Font, Brushes::White, RectangleF(0, alto * 0.43f, (float)ancho, 40), centrado);
				g->DrawString(L"Esc para continuar   ·   Q para volver al menú", this->Font, Brushes::Gainsboro,
					RectangleF(0, alto * 0.43f + 45, (float)ancho, 40), centrado);
				delete centrado;
			}

			Graphics^ canvas = pnlSprite->CreateGraphics();
			bufferPantalla->Render(canvas);
			delete canvas;
		}

		void empezarDiscurso()
		{
			if (historiaHecha || cerrado) return;
			historiaHecha = true;
			iniciarTransicion();
			timer1->Stop();
			Sonido::nivel(true);
			FrmCinematica^ voz = gcnew FrmCinematica(L"nivel1_nuevas\\discurso_n1.gif", L"discurso_n1_voz.wav", true);
			voz->sobreMusicaDeNivel();
			mostrarCine(voz);
			delete voz;
			Sonido::detener();
			FrmCinematica^ fin = gcnew FrmCinematica(L"nivel1_nuevas\\final_n1.gif", L"final_n1_voz_y_musica.wav", true);
			mostrarCine(fin);
			delete fin;
			if (juego != nullptr) juego->iniciarBoxer();
			Sonido::nivel(true);
			Sonido::vozSobreNivel(L"nivel1_voces/N1_20_BOXER.wav");
			terminarTransicion();
			timer1->Start();
		}

		void iniciarTransicion()
		{
			if (transicion) return;
			transicion = true;
			teclaPresionada = Ninguno;
			dibujarJuego();
		}

		void terminarTransicion()
		{
			primerCuadro = false;
			transicion = false;
			relojAnterior = relojFinoMs->ElapsedMilliseconds;
			pnlSprite->Invalidate();
		}

		void mostrarCine(FrmCinematica^ cine)
		{
			if (cine == nullptr) return;
			if (cine->alistar()) cine->ShowDialog(this);
			ignorarPHastaSoltar = true;
		}

		void guardarTramoSigilo(int tramo)
		{
			if (juego != nullptr)
			{
				juego->guardarTramoSigilo(tramo);
				puntosMaximos = Math::Max(puntosMaximos, juego->puntosHistoria());
				capituloMaximo = 3;
			}
		}

		bool abrirTramoSigilo()
		{
			int tramo = juego->tramoSigiloIntegrado();
			if (tramo < 0) return false;
			iniciarTransicion();
			timer1->Stop();
			teclaPresionada = Ninguno;
			derrotaIntegrada = abrirSigiloIntegrado(this, tramo, gcnew System::Action<int>(this, &FrmSprite::guardarTramoSigilo));
			this->Close();
			return true;
		}


		void reproducirCorte(const char* id)
		{
			String^ gif = nullptr;
			FrmCinematica^ cine = nullptr;
			if (strcmp(id, "n2_01") == 0) gif = L"niveles_2_3/cinematicas/n2_01_rastro_y_plan.gif";
			else if (strcmp(id, "n2_02") == 0) gif = L"niveles_2_3/cinematicas/n2_02_piso1.gif";
			else if (strcmp(id, "n2_jones") == 0) gif = L"niveles_2_3/cinematicas/n2_02_jones_piso2.gif";
			else if (strcmp(id, "n2_03") == 0) gif = L"niveles_2_3/cinematicas/n2_03_granja_animal.gif";
			else if (strcmp(id, "n3_00") == 0) gif = L"niveles_2_3/cinematicas/n3_00_molino_y_trampa.gif";
			else if (strcmp(id, "n3_01") == 0) gif = L"niveles_2_3/cinematicas/n3_01_acusacion_y_exilio.gif";
			else if (strcmp(id, "n3_molino") == 0) gif = L"niveles_2_3/cinematicas/n3_01_molino_usurpado.gif";
			else if (strcmp(id, "n3_recuerdo") == 0) gif = L"niveles_2_3/cinematicas/n3_02_recuerdo.gif";
			else if (strcmp(id, "n3_reencuentro") == 0) gif = L"niveles_2_3/cinematicas/n3_02_reencuentro.gif";
			else if (strcmp(id, "n3_festejo") == 0) gif = L"niveles_2_3/cinematicas/n3_04_granja_libre.gif";
			else if (strcmp(id, "n3_mensaje") == 0) gif = L"niveles_2_3/cinematicas/n3_04_mensaje_cuervo.gif";
			if (gif != nullptr)
			{
				bool mezclaCompleta = strcmp(id, "n3_molino") == 0;
				cine = gcnew FrmCinematica(gif, mezclaCompleta ? L"n3_01m.wav" : L"", true);
				if (!mezclaCompleta)
				{
					Sonido::nivel(true);
					cine->sobreMusicaDeNivel();
				}
				if (strcmp(id, "n2_01") == 0)
				{
					cine->agregarVoz(200, Path::Combine(Application::StartupPath, "assets", "audio", L"n2_01a.wav"));
					cine->agregarVoz(5000, Path::Combine(Application::StartupPath, "assets", "audio", L"n2_01b.wav"));
					cine->agregarVoz(9550, Path::Combine(Application::StartupPath, "assets", "audio", L"n2_01c.wav"));
				}
				else if (strcmp(id, "n2_02") == 0)
				{
					cine->agregarVoz(0, Path::Combine(Application::StartupPath, "assets", "audio", L"n2_02j.wav"));
				}
				else if (strcmp(id, "n2_jones") == 0)
					cine->agregarVoz(0, Path::Combine(Application::StartupPath, "assets", "audio", L"n2_02s.wav"));
				else if (strcmp(id, "n2_03") == 0)
					cine->agregarVoz(0, Path::Combine(Application::StartupPath, "assets", "audio", L"n2_03f.wav"));
				else if (strcmp(id, "n3_00") == 0)
					cine->agregarVoz(0, Path::Combine(Application::StartupPath, "assets", "audio", L"n3_00m.wav"));
				else if (strcmp(id, "n3_01") == 0)
					cine->agregarVoz(0, Path::Combine(Application::StartupPath, "assets", "audio", L"n3_01e.wav"));
				else if (strcmp(id, "n3_recuerdo") == 0)
					cine->agregarVoz(0, Path::Combine(Application::StartupPath, "assets", "audio", L"n3_02r.wav"));
				else if (strcmp(id, "n3_reencuentro") == 0)
					cine->agregarVoz(0, Path::Combine(Application::StartupPath, "assets", "audio", L"n3_02b.wav"));
				else if (strcmp(id, "n3_festejo") == 0)
					cine->agregarVoz(0, Path::Combine(Application::StartupPath, "assets", "audio", L"n3_04f.wav"));
				else if (strcmp(id, "n3_mensaje") == 0)
					cine->agregarVoz(0, Path::Combine(Application::StartupPath, "assets", "audio", L"n3_04c.wav"));
				mostrarCine(cine);
				delete cine;
			}
			if (juego != nullptr) juego->confirmarCorte(id);
		}

		void jugarCorte(const char* id)
		{
			bool seguia = timer1->Enabled;
			bool transicionExterior = transicion;
			iniciarTransicion();
			timer1->Stop();
			std::string pendiente(id);
			while (!pendiente.empty() && !cerrado && !this->IsDisposed)
			{
				reproducirCorte(pendiente.c_str());
				pendiente = juego->consumirCorte();
			}
			if (abrirTramoSigilo()) return;
			if (!yaPantallaCompleta()) cubrirPantalla();
			Sonido::nivel(false);
			if (!transicionExterior) terminarTransicion();
			if (seguia) timer1->Start();
		}

		bool reproducirCortePendiente()
		{
			std::string corte = juego->consumirCorte();
			if (corte.empty()) return false;
			jugarCorte(corte.c_str());
			return true;
		}

		void lanzarPlan()
		{
			iniciarTransicion();
			timer1->Stop();
			Sonido::nivel(true);
			FrmCinematica^ plan = gcnew FrmCinematica(L"nivel1_nuevas\\plan_n1.gif", L"plan_n1_voz.wav", true);
			plan->sobreMusicaDeNivel();
			mostrarCine(plan);
			delete plan;
			Sonido::cortarVoz();
			jugarCorte("n2_01");
			if (juego != nullptr) juego->iniciarCamino();
			Sonido::nivel(false);
			terminarTransicion();
			timer1->Start();
		}

		void empezarEspera()
		{
			if (discurso) return;
			discurso = true;
			discursoFinal = false;
			frase = 0;
			letras = 0;
			boca = 0;
			acumLetra = 0;
			avanceListo = true;
			teclaPresionada = Ninguno;
			voces = nullptr;
			Sonido::nivel(true);
			String^ faltan = ATexto(juego->getNombresSinLiberar());
			frases = gcnew cli::array<String^>(3);
			frases[0] = L"Todavia no cruzo. Faltan corrales por liberar.";
			frases[1] = L"Falta liberar a: " + faltan + L".";
			frases[2] = L"Cuando los cinco corrales esten liberados, esta puerta nos deja pasar.";
		}

		void empezarCuervo()
		{
			if (discurso) return;
			discurso = true;
			discursoFinal = false;
			frase = 0;
			letras = 0;
			boca = 0;
			acumLetra = 0;
			avanceListo = true;
			teclaPresionada = Ninguno;
			Sonido::nivel(true);
			//HAMP Explica: 0 habla el Viejo Mayor y 1 habla el cuervo.
			int tipo = juego->getTipoCuervo();
			if (tipo == 2)
			{
				frases = gcnew cli::array<String^>(4);
				voces = gcnew cli::array<int>(4);
				voces[0] = 0; voces[1] = 1; voces[2] = 0; voces[3] = 1;
				frases[0] = L"Cuervo. Los corrales siguen con candado.";
				frases[1] = L"Sin llaves no pico ninguno, Mayor.";
				frases[2] = L"Las ratas las escondieron en el altillo.";
				frases[3] = L"Traelas. Cada porton lo abres tu. Jones sigue en la cabana.";
			}
			else if (tipo == 3)
			{
				frases = gcnew cli::array<String^>(4);
				voces = gcnew cli::array<int>(4);
				voces[0] = 0; voces[1] = 1; voces[2] = 0; voces[3] = 1;
				frases[0] = L"Cuervo, esos corrales ya estan liberados.";
				frases[1] = L"Entonces no grazno otra vez.";
				frases[2] = L"Sigo hacia la puerta del fondo.";
				frases[3] = L"Entra cuando los cinco corrales esten liberados.";
			}
			else if (tipo == 0)
			{
				frases = gcnew cli::array<String^>(4);
				voces = gcnew cli::array<int>(4);
				voces[0] = 0; voces[1] = 1; voces[2] = 0; voces[3] = 1;
				frases[0] = L"Cuervo, donde esta Jones?";
				frases[1] = L"En la cabana, con el grano. Yo no abro los candados.";
				frases[2] = L"Abre tu cada corral y traelos al salon.";
				frases[3] = L"Aun no son libres. La carreta sale al amanecer.";
			}
			else
			{
				String^ faltan = ATexto(juego->getNombresSinLlave());
				frases = gcnew cli::array<String^>(4);
				voces = gcnew cli::array<int>(4);
				voces[0] = 0; voces[1] = 1; voces[2] = 0; voces[3] = 1;
				frases[0] = L"Cuervo, abre los corrales.";
				frases[1] = L"No. La llave la usas tu en el porton.";
				frases[2] = (juego->getTotalLlaves() < 5)
					? (L"Aun faltan las llaves: " + faltan + L".")
					: L"Ya tienes las cinco. Falta abrir el porton que sigue cerrado.";
				frases[3] = L"Jones esta en la cabana. Esta granja todavia no es libre.";
			}
		}

		void avanzarDiscurso()
		{
			if (!discurso || frases == nullptr) return;
			if (frase < frases->Length && letras < frases[frase]->Length)
			{
				letras = frases[frase]->Length;
				return;
			}
			frase++;
			letras = 0;
			boca = 0;
			acumLetra = 0;
			acumLetra = 0;
			if (frase >= frases->Length)
			{
				if (discursoFinal)
				{
					discurso = false;
					frases = nullptr;
					voces = nullptr;
					teclaPresionada = Ninguno;
					timer1->Stop();
					Sonido::detener();
					FrmCinematica^ fin = gcnew FrmCinematica(L"nivel1_nuevas\\final_n1.gif", L"final_n1_voz_y_musica.wav", true);
					mostrarCine(fin);
					delete fin;
					cerrado = true;
					this->Close();
				}
				else
				{
					discurso = false;
					frases = nullptr;
					voces = nullptr;
					Sonido::nivel(false);
				}
			}
		}

		void dibujarLinea(Graphics^ g, int ancho, int alto)
		{
			SolidBrush^ caja = gcnew SolidBrush(Color::FromArgb(230, 24, 18, 14));
			Pen^ borde = gcnew Pen(Color::FromArgb(255, 214, 168, 72), 3);
			SolidBrush^ crema = gcnew SolidBrush(Color::FromArgb(236, 226, 206));
			Drawing::Font^ fuente = fuenteHud != nullptr ? fuenteHud : gcnew Drawing::Font(L"Georgia", 16);
			int y = alto - 120;
			g->FillRectangle(caja, 40, y, ancho - 80, 78);
			g->DrawRectangle(borde, 40, y, ancho - 80, 78);
			String^ escrito = respuestaEnConsulta != nullptr ? L"El animal está pensando…" :
				linea == nullptr || linea->Length == 0 ? L"Escribe aquí y pulsa Enter" : linea;
			g->DrawString(escrito, fuente, crema, RectangleF(56, (float)y + 16, (float)ancho - 120, 48));
			delete caja;
			delete borde;
			delete crema;
			if (fuenteHud == nullptr) delete fuente;
		}

		void dibujarCreditos(Graphics^ g, int ancho, int alto)
		{
			SolidBrush^ velo = gcnew SolidBrush(Color::FromArgb(220, 16, 12, 10));
			g->FillRectangle(velo, 0, 0, ancho, alto);
			delete velo;
			Drawing::Font^ titulo = gcnew Drawing::Font(L"Georgia", 28, FontStyle::Bold);
			Drawing::Font^ cuerpo = gcnew Drawing::Font(L"Georgia", 16);
			SolidBrush^ oro = gcnew SolidBrush(Color::FromArgb(232, 190, 96));
			SolidBrush^ crema = gcnew SolidBrush(Color::FromArgb(236, 226, 206));
			SolidBrush^ tinta = gcnew SolidBrush(Color::FromArgb(32, 24, 18));
			if (juego != nullptr && juego->enGranjaLibre())
			{
				g->DrawString(L"Granja Animal", titulo, oro, 70.0f, 70.0f);
				g->DrawString(L"El cuervo lleva el mensaje a las granjas vecinas.", cuerpo, crema, 70.0f, 140.0f);
				g->FillRectangle(oro, 70, 230, 280, 52);
				g->DrawString(L"Volver al men\u00fa", cuerpo, tinta, 100.0f, 242.0f);
				zonaMenu = System::Drawing::Rectangle(70, 230, 280, 52);
				zonaRejuego = System::Drawing::Rectangle::Empty;
			}
			else if (juego != nullptr && juego->esMapaNuevo() && !juego->yaEligio())
			{
				g->DrawString(L"¿Debemos entregar todo el poder a un solo animal?", titulo, oro, 70.0f, 70.0f);
				g->FillRectangle(oro, 70, 180, 340, 64);
				g->FillRectangle(oro, 440, 180, 340, 64);
				g->DrawString(L"Si, a Bola de Nieve", cuerpo, tinta, 100.0f, 198.0f);
				g->DrawString(L"No, decide la asamblea", cuerpo, tinta, 470.0f, 198.0f);
				zonaMenu = System::Drawing::Rectangle(70, 180, 340, 64);
				zonaRejuego = System::Drawing::Rectangle(440, 180, 340, 64);
			}
			else if (juego != nullptr && juego->yaEligio())
			{
				g->DrawString(L"Por Boxer. Por todos.", titulo, oro, 70.0f, 70.0f);
				g->DrawString(gcnew String(juego->getAviso().c_str()), cuerpo, crema, 70.0f, 140.0f);
				g->DrawString(L"Equipo: Alania, Rodriguez, Franck, Alonzo.", cuerpo, crema, 70.0f, 220.0f);
				g->FillRectangle(oro, 70, 300, 280, 52);
				g->DrawString(L"Volver al menu", cuerpo, tinta, 100.0f, 312.0f);
				zonaMenu = System::Drawing::Rectangle(70, 300, 280, 52);
				zonaRejuego = System::Drawing::Rectangle(0, 0, 0, 0);
			}
			else
			{
				g->DrawString(L"Fin del nivel 1 — La promesa", titulo, oro, 70.0f, 70.0f);
				g->DrawString(L"Decidieron marchar juntos hacia la cabana.", cuerpo, crema, 70.0f, 140.0f);
				g->DrawString(L"Equipo: Alania, Rodriguez, Franck, Alonzo.", cuerpo, crema, 70.0f, 220.0f);
				g->FillRectangle(oro, 70, 300, 280, 52);
				g->FillRectangle(oro, 380, 300, 280, 52);
				g->DrawString(L"Volver al menu", cuerpo, tinta, 100.0f, 312.0f);
				g->DrawString(L"Rejugar", cuerpo, tinta, 460.0f, 312.0f);
				zonaMenu = System::Drawing::Rectangle(70, 300, 280, 52);
				zonaRejuego = System::Drawing::Rectangle(380, 300, 280, 52);
			}
			delete titulo;
			delete cuerpo;
			delete oro;
			delete crema;
			delete tinta;
		}

		void reproducirPendientes()
		{
			if (juego == nullptr) return;
			std::string voz = juego->consumirVoz();
			if (!voz.empty()) Sonido::vozSobreNivel(ATexto(voz));
			std::string fx = juego->consumirFx();
			if (!fx.empty()) Sonido::efecto(ATexto(fx));
		}

		void dibujarDiscurso(Graphics^ g, int ancho, int alto)
		{
			if (frases == nullptr || frase < 0 || frase >= frases->Length) return;
			if (fuenteNombre == nullptr)
			{
				fuenteNombre = gcnew Drawing::Font(L"Georgia", 18, FontStyle::Bold);
				fuenteHabla = gcnew Drawing::Font(L"Georgia", 20, FontStyle::Regular);
				fuentePie = gcnew Drawing::Font(L"Georgia", 13, FontStyle::Italic);
			}

			SolidBrush^ velo = gcnew SolidBrush(Color::FromArgb(150, 8, 6, 4));
			g->FillRectangle(velo, 0, 0, ancho, alto);
			delete velo;

			int cajaX = 48;
			int cajaAncho = ancho - 96;
			int cajaAlto = 210;
			int cajaY = alto - cajaAlto - 36;
			if (cajaY < 20) cajaY = 20;

			SolidBrush^ caja = gcnew SolidBrush(Color::FromArgb(242, 32, 24, 18));
			Pen^ borde = gcnew Pen(Color::FromArgb(255, 214, 168, 72), 4);
			g->FillRectangle(caja, cajaX, cajaY, cajaAncho, cajaAlto);
			g->DrawRectangle(borde, cajaX, cajaY, cajaAncho, cajaAlto);
			delete caja;
			delete borde;

			int voz = 0;
			if (voces != nullptr && frase < voces->Length) voz = voces[frase];
			bool esCuervo = voz == 1;
			Bitmap^ retrato = esCuervo ? imgCuervo : viejo;
			String^ nombre = esCuervo ? L"CUERVO" : L"VIEJO MAYOR";

			int lado = 168;
			int retratoX = cajaX + 18;
			int hablando = letras < frases[frase]->Length;
			int rebote = hablando && ((boca / 5) % 2 == 1) ? -6 : 0;
			int retratoY = cajaY + 22 + rebote;
			if (retrato != nullptr && retrato->Width >= 4 && retrato->Height >= 4)
			{
				int celdaX = retrato->Width / 4;
				int celdaY = retrato->Height / 4;
				int cuadro = hablando ? ((boca / 8) % 2) : 0;
				System::Drawing::Rectangle origen(cuadro * celdaX, 0, celdaX, celdaY);
				g->InterpolationMode = System::Drawing::Drawing2D::InterpolationMode::HighQualityBilinear;
				g->DrawImage(retrato, System::Drawing::Rectangle(retratoX, retratoY, lado, lado), origen, GraphicsUnit::Pixel);
			}

			int textoX = retratoX + lado + 22;
			int textoAncho = cajaX + cajaAncho - textoX - 24;
			if (textoAncho < 80) textoAncho = 80;

			Color tintaNombre = esCuervo ? Color::FromArgb(255, 186, 198, 214) : Color::FromArgb(255, 232, 190, 96);
			SolidBrush^ oro = gcnew SolidBrush(tintaNombre);
			SolidBrush^ blanco = gcnew SolidBrush(Color::White);
			SolidBrush^ pie = gcnew SolidBrush(Color::FromArgb(255, 210, 196, 150));
			g->TextRenderingHint = System::Drawing::Text::TextRenderingHint::AntiAliasGridFit;
			g->DrawString(nombre, fuenteNombre, oro, (float)textoX, (float)(cajaY + 16));

			String^ dicho = frases[frase];
			if (letras < dicho->Length) dicho = dicho->Substring(0, letras);
			RectangleF zona((float)textoX, (float)(cajaY + 58), (float)textoAncho, 110);
			g->DrawString(dicho, fuenteHabla, blanco, zona);

			if (!hablando)
			{
				bool ultima = frase + 1 >= frases->Length;
				String^ ayuda = L"E   continuar";
				if (ultima && discursoFinal) ayuda = L"E   terminar";
				if (ultima && !discursoFinal) ayuda = L"E   seguir";
				if ((boca / 12) % 2 == 0)
					g->DrawString(ayuda, fuentePie, pie, (float)textoX, (float)(cajaY + cajaAlto - 36));
			}

			delete oro;
			delete blanco;
			delete pie;
		}

		System::Void FrmSprite_Load(System::Object^ sender, System::EventArgs^ e)
		{
			try
			{
				fondoCorrales = cargarImagen("fondo_corrales.png");
				fondoAltillo = cargarImagen("fondo_altillo.png");
				fondoPodio = cargarImagen("fondo_podio.png");
				paja = cargarImagen("paja.png");
				cercaH = cargarImagen("cerca_horizontal.png");
				cercaL = cargarImagen("cerca_lateral.png");
				portonCerrado = cargarImagen("porton_cerrado.png");
				portonAbierto = cargarImagen("porton_abierto.png");
				escondite = cargarImagen("escondite.png");
				banco = cargarImagen("banco.png");
				tarima = cargarImagen("tarima_atril.png");
				imgCerdo = cargarImagen("cerdo_corral.png");
				boxer = cargarImagen("boxer.png");
				oveja = cargarImagen("oveja.png");
				vaca = cargarImagen("vaca.png");
				gallina = cargarImagen("gallina.png");
				viejo = cargarImagen("viejo_mayor.png");
				imgCuervo = cargarImagen("cuervo.png");
				imgRatas = cargarImagen("ratas_llaves_con_sombra.png");
			}
			catch (Exception^ ex)
			{
				MessageBox::Show(ex->Message, L"No se pudieron cargar las imagenes");
				this->Close();
				return;
			}

			String^ carpeta = Path::Combine(Application::StartupPath, "datos");
			std::string ruta = msclr::interop::marshal_as<std::string>(carpeta);
			cubrirPantalla();
			juego = new Juego(ruta, continuarPartida, capituloInicio);
			if (!juego->getListo())
			{
				MessageBox::Show(ATexto(juego->getError()), L"No se pudo armar el nivel");
				this->Close();
				return;
			}
			finalYaGuardado = juego->terminoCampania();
			puntosMaximos = juego->puntosHistoria();
			capituloMaximo = juego->capituloDelPuntaje();
			try
			{
				dialogoIA = gcnew DialogoVnai(CredencialesVnai::Leer(), ParametrosJuego::Valor(AjusteJuego::ConsultasIA));
				estadoDialogo = dialogoIA->Estado;
			}
			catch (Exception^) { dialogoIA = nullptr; }
			trabajadorIA = gcnew BackgroundWorker();
			trabajadorIA->DoWork += gcnew DoWorkEventHandler(this, &FrmSprite::ConsultarRespuesta);
			trabajadorIA->RunWorkerCompleted += gcnew RunWorkerCompletedEventHandler(this, &FrmSprite::TerminoConsulta);

			juego->tomarImagenes(fondoCorrales, fondoAltillo, fondoPodio, paja, cercaH, cercaL,
				portonCerrado, portonAbierto, escondite, banco, tarima, imgCerdo, boxer, oveja,
				vaca, gallina, viejo, imgCuervo, imgRatas);
			juego->tomarAtlas(
				cargarAtlas("viejo_mayor_8x8.png"), cargarAtlas("cerdo_8x8.png"),
				cargarAtlas("boxer_8x8.png"), cargarAtlas("oveja_8x8.png"),
				cargarAtlas("vaca_8x8.png"), cargarAtlas("gallina_8x8.png"),
				cargarAtlas("cuervo_8x8.png"), cargarAtlas("rata_azul_8x8.png"),
				cargarAtlas("rata_verde_8x8.png"), cargarAtlas("rata_roja_8x8.png"),
				cargarAtlas("rata_dorada_8x8.png"), cargarAtlas("rata_plateada_8x8.png"));
			juego->tomarJefes(
				cargarAtlas("bola_de_nieve_8x8.png"), cargarAtlas("napoleon_8x8.png"),
				cargarAtlas("jones_8x8.png"), cargarAtlas("cazador_8x8.png"));
			juego->tomarEmociones(
				cargarAtlas("emociones_podio/vaca_emociones_5x1.png"),
				cargarAtlas("emociones_podio/gallina_emociones_5x1.png"),
				cargarAtlas("emociones_podio/oveja_emociones_5x1.png"),
				cargarAtlas("emociones_podio/cerdito_emociones_5x1.png"));
			teclaPresionada = Ninguno;
			timeBeginPeriod(1);
			relojFino = true;
			timer1->Enabled = true;
			if (juego->getFase() == 1) Sonido::nivel(true);
			else Sonido::nivel(false);
		}

		System::Void FrmSprite_FormClosed(System::Object^ sender, FormClosedEventArgs^ e)
		{
			cerrado = true;
			Sonido::detener();
		}

		System::Void timer1_Tick(System::Object^ sender, System::EventArgs^ e)
		{
			if (juego == nullptr || cerrado) return;
			if (pausa || transicion || juego->getDerrota()) return;
			if (abrirTramoSigilo()) return;
			if (reproducirCortePendiente()) return;
			int ancho = pnlSprite->Width;
			int alto = pnlSprite->Height;
			if (ancho <= 0 || alto <= 0) return;

			long long marca = relojFinoMs->ElapsedMilliseconds;
			int dt = (int)(marca - relojAnterior);
			if (relojAnterior == 0) dt = 16;
			if (dt < 0) dt = 0;
			relojAnterior = marca;

			if (juego->getTerminado() && !discurso && juego->getFase() == 0 && !juego->enCreditos() && !historiaHecha)
			{
				empezarDiscurso();
				return;
			}
			else if (juego->consumirEspera() && !discurso && juego->getFase() == 0) empezarEspera();
			if (discurso)
			{
				teclaPresionada = Ninguno;
				if (frases != nullptr && frase < frases->Length && letras < frases[frase]->Length)
				{
					acumLetra += dt;
					if (acumLetra >= 45)
					{
						acumLetra = 0;
						letras++;
						boca++;
					}
				}
				else boca++;
			}

			if (juego->getEsperaTexto()) teclaPresionada = Ninguno;

			juego->mover(teclaPresionada, ancho, alto, dt);
			puntosMaximos = Math::Max(puntosMaximos, juego->puntosHistoria());
			capituloMaximo = Math::Max(capituloMaximo, juego->capituloDelPuntaje());
			if (juego->getDerrota())
			{
				teclaPresionada = Ninguno;
				reproducirPendientes();
				dibujarJuego();
				return;
			}
			if (abrirTramoSigilo()) return;
			juego->tickCierre();
			reproducirPendientes();
			if (reproducirCortePendiente()) return;
			if (!juego->enCreditos() && juego->hayPlan() && !Sonido::vozActiva())
			{
				juego->consumirPlan();
				lanzarPlan();
				return;
			}
			String^ ahora = ATexto(juego->getAviso());
			if (!String::Equals(ahora, avisoTexto))
			{
				avisoTexto = ahora;
				avisoMs = 4500;
			}
			else if (avisoMs > 0)
			{
				avisoMs -= dt;
				if (avisoMs < 0) avisoMs = 0;
			}
			primerCuadro = false;
			dibujarJuego();
		}

		System::Void pnlSprite_Paint(System::Object^ sender, PaintEventArgs^ e)
		{
			dibujarJuego();
		}

		System::Void FrmSprite_KeyDown(System::Object^ sender, KeyEventArgs^ e)
		{
			if (juego == nullptr || transicion) return;
			if (e->KeyCode == Keys::Escape)
			{
				if (!escAbajo)
				{
					escAbajo = true;
					pausa = !pausa;
					teclaPresionada = Ninguno;
					juego->teclaEmbestidaFinal(false);
					Sonido::pausar(pausa);
					if (!pausa && consultaTerminada) AplicarRespuesta(clasificacionLista);
					relojAnterior = relojFinoMs->ElapsedMilliseconds;
					dibujarJuego();
				}
				e->SuppressKeyPress = true;
				return;
			}
			if (pausa)
			{
				if (e->KeyCode == Keys::Q) this->Close();
				e->SuppressKeyPress = true;
				return;
			}
			if (juego->getDerrota())
			{
				if (e->KeyCode == Keys::Enter || e->KeyCode == Keys::R)
				{
					teclaPresionada = Ninguno;
					juego->reintentarTrasDerrota();
					relojAnterior = relojFinoMs->ElapsedMilliseconds;
					dibujarJuego();
				}
				e->SuppressKeyPress = true;
				return;
			}

			if (juego->enCreditos())
			{
				if (juego->preguntaAbierta())
				{
					if (e->KeyCode == Keys::D1 || e->KeyCode == Keys::NumPad1) juego->elegirFinal(1);
					if (e->KeyCode == Keys::D2 || e->KeyCode == Keys::NumPad2) juego->elegirFinal(2);
					return;
				}
				if (e->KeyCode == Keys::R)
				{
					quiereRejuego = true;
					Sonido::detener();
					this->Close();
				}
				else if (e->KeyCode == Keys::E || e->KeyCode == Keys::Enter)
				{
					quiereRejuego = false;
					Sonido::detener();
					this->Close();
				}
				return;
			}
			if (e->KeyCode == Keys::P && !juego->getEsperaTexto())
			{
				e->Handled = true;
				if (ignorarPHastaSoltar || pAbajo) return;
				pAbajo = true;
				teclaPresionada = Ninguno;
				juego->saltarHastaSiguienteCine();
				reproducirCortePendiente();
				return;
			}
			if (juego->getEsperaTexto())
			{
				teclaPresionada = Ninguno;
				if (respuestaEnConsulta == nullptr && e->KeyCode == Keys::Back && linea != nullptr && linea->Length > 0)
					linea = linea->Substring(0, linea->Length - 1);
				if (e->KeyCode == Keys::Enter)
				{
					EnviarRespuesta();
					e->SuppressKeyPress = true;
				}
				e->Handled = true;
				return;
			}
			if (discurso)
			{
				bool seguir = e->KeyCode == Keys::E || e->KeyCode == Keys::D3 || e->KeyCode == Keys::NumPad3 || e->KeyCode == Keys::Enter || e->KeyCode == Keys::Space;
				if (seguir && avanceListo)
				{
					avanzarDiscurso();
					avanceListo = false;
				}
				e->Handled = true;
				return;
			}
			if (e->KeyCode == Keys::F1)
			{
				juego->alternarDebug();
				return;
			}
			if (e->KeyCode == Keys::F2)
			{
				juego->alternarEditor();
				teclaPresionada = Ninguno;
				return;
			}
			if (e->KeyCode == Keys::Q)
			{
				if (juego->enCorredorFinal())
				{
					juego->teclaEmbestidaFinal(true);
					return;
				}
				if (juego->enCamino() || juego->enGranjaAnimal() || juego->enExilio() || juego->enGranjaLibre()) return;
				if (juego->enCasaJones()) juego->golpear();
				else juego->usarEmbestida();
				return;
			}
			if (e->Control && e->KeyCode == Keys::S)
			{
				juego->guardarPiezas();
				return;
			}
			if (e->KeyCode == Keys::Space)
			{
				if (!espacioAbajo && !juego->enCamino() && !juego->enGranjaAnimal() && !juego->enExilio()
					&& !juego->enCorredorFinal() && !juego->enGranjaLibre())
				{
					if (juego->enCasaJones()) juego->lanzar();
					else juego->lanzarHerradura();
				}
				espacioAbajo = true;
				return;
			}
			if (e->KeyCode == Keys::E || e->KeyCode == Keys::D3 || e->KeyCode == Keys::NumPad3)
			{
				if (juego->enCamino() || juego->enGranjaAnimal())
				{
					if (interaccionAbajo) return;
					interaccionAbajo = true;
				}
				juego->interactuar();
				if (reproducirCortePendiente()) return;
				if (juego->getEsperaTexto())
				{
					linea = L"";
					e->SuppressKeyPress = true;
				}
				return;
			}

			bool esMovimiento = false;
			if (e->KeyCode == Keys::Down || e->KeyCode == Keys::S) { teclaPresionada = Abajo; esMovimiento = true; }
			if (e->KeyCode == Keys::Left || e->KeyCode == Keys::A) { teclaPresionada = Izquierda; esMovimiento = true; }
			if (e->KeyCode == Keys::Right || e->KeyCode == Keys::D) { teclaPresionada = Derecha; esMovimiento = true; }
			if (e->KeyCode == Keys::Up || e->KeyCode == Keys::W) { teclaPresionada = Arriba; esMovimiento = true; }
			if (esMovimiento) e->Handled = true;
		}

		System::Void FrmSprite_KeyPress(System::Object^ sender, KeyPressEventArgs^ e)
		{
			if (pausa || juego == nullptr || !juego->getEsperaTexto() || respuestaEnConsulta != nullptr) return;
			if (e->KeyChar < 32) return;
			if (linea == nullptr) linea = L"";
			if (linea->Length < 180) linea += gcnew String(e->KeyChar, 1);
			e->Handled = true;
		}

		System::Void FrmSprite_KeyUp(System::Object^ sender, KeyEventArgs^ e)
		{
			if (e->KeyCode == Keys::Escape) escAbajo = false;
			if (e->KeyCode == Keys::P)
			{
				pAbajo = false;
				ignorarPHastaSoltar = false;
			}
			if (e->KeyCode == Keys::Space) espacioAbajo = false;
			if (e->KeyCode == Keys::Q && juego != nullptr) juego->teclaEmbestidaFinal(false);
			if (e->KeyCode == Keys::E || e->KeyCode == Keys::D3 || e->KeyCode == Keys::NumPad3)
				interaccionAbajo = false;
			if (e->KeyCode == Keys::E || e->KeyCode == Keys::D3 || e->KeyCode == Keys::NumPad3 || e->KeyCode == Keys::Enter || e->KeyCode == Keys::Space)
				avanceListo = true;
			if (e->KeyCode == Keys::Down || e->KeyCode == Keys::S)
			{
				if (teclaPresionada == Abajo) teclaPresionada = Ninguno;
			}
			if (e->KeyCode == Keys::Left || e->KeyCode == Keys::A)
			{
				if (teclaPresionada == Izquierda) teclaPresionada = Ninguno;
			}
			if (e->KeyCode == Keys::Right || e->KeyCode == Keys::D)
			{
				if (teclaPresionada == Derecha) teclaPresionada = Ninguno;
			}
			if (e->KeyCode == Keys::Up || e->KeyCode == Keys::W)
			{
				if (teclaPresionada == Arriba) teclaPresionada = Ninguno;
			}
		}

		System::Void FrmSprite_Deactivate(System::Object^ sender, System::EventArgs^ e)
		{
			teclaPresionada = Ninguno;
			interaccionAbajo = escAbajo = false;
			if (juego != nullptr)
			{
				juego->teclaEmbestidaFinal(false);
				juego->soltarArrastre();
			}
		}

		System::Void pnlSprite_MouseDown(System::Object^ sender, MouseEventArgs^ e)
		{
			if (pausa || juego == nullptr) return;
			if (juego->enCreditos() && e->Button == System::Windows::Forms::MouseButtons::Left)
			{
				bool menu = zonaMenu.Contains(e->X, e->Y);
				bool otra = zonaRejuego.Contains(e->X, e->Y);
				if (!menu && !otra) return;
				if (juego->preguntaAbierta())
				{
					juego->elegirFinal(menu ? 1 : 2);
					return;
				}
				quiereRejuego = otra;
				Sonido::detener();
				this->Close();
				return;
			}
			if (discurso && e->Button == System::Windows::Forms::MouseButtons::Left)
			{
				avanzarDiscurso();
				return;
			}
			if (!juego->getEditor()) return;
			if (e->Button != System::Windows::Forms::MouseButtons::Left) return;
			bool grupo = (Control::ModifierKeys & Keys::Shift) == Keys::Shift;
			juego->empezarArrastre(juego->mundoX(e->X), juego->mundoY(e->Y), grupo);
		}

		System::Void pnlSprite_MouseMove(System::Object^ sender, MouseEventArgs^ e)
		{
			if (pausa || juego == nullptr || !juego->getEditor()) return;
			juego->arrastrar(juego->mundoX(e->X), juego->mundoY(e->Y));
		}

		System::Void pnlSprite_MouseUp(System::Object^ sender, MouseEventArgs^ e)
		{
			if (juego != nullptr) juego->soltarArrastre();
		}

	protected:
		//HAMP Explica: la flecha no navega entre controles. KeyDown la guarda y KeyUp la suelta.
		virtual bool ProcessCmdKey(Message% msg, Keys keyData) override
		{
			Keys k = keyData & Keys::KeyCode;
			if (k == Keys::Left || k == Keys::Right || k == Keys::Up || k == Keys::Down)
				return false;
			return Form::ProcessCmdKey(msg, keyData);
		}

		virtual bool IsInputKey(Keys keyData) override
		{
			Keys k = keyData & Keys::KeyCode;
			if (k == Keys::Left || k == Keys::Right || k == Keys::Up || k == Keys::Down) return true;
			return Form::IsInputKey(keyData);
		}
	};
}
