#pragma once

namespace RebelionGranja
{
	using namespace System;
	using namespace System::Collections::Generic;
	using namespace System::Globalization;
	using namespace System::IO;
	using namespace System::Security::Cryptography;
	using namespace System::Text;
	using System::Threading::Mutex;

	public enum class AjusteJuego { VidasBoxer, Herraduras, VidasSigilo, VidasDuelo, VidasNapoleon, ConsultasIA };

	public ref class ParametrosJuego sealed
	{
	public:
		static initonly cli::array<String^>^ Claves = gcnew cli::array<String^>{
			L"VIDAS_BOXER", L"HERRADURAS_BOXER", L"VIDAS_BOLA_SIGILO", L"VIDAS_BOLA_DUELO",
			L"VIDAS_NAPOLEON", L"CONSULTAS_IA_POR_PARTIDA"};
		static initonly cli::array<int>^ Minimos = gcnew cli::array<int>{1, 0, 1, 1, 3, 0};
		static initonly cli::array<int>^ Maximos = gcnew cli::array<int>{3, 4, 5, 5, 5, 24};
		cli::array<int>^ Valores;
		String^ Jugador = L"Jugador";

		ParametrosJuego() { Valores = safe_cast<cli::array<int>^>(ValoresIniciales->Clone()); }

		static property ParametrosJuego^ Actual;

		static int Valor(AjusteJuego ajuste)
		{
			return Actual == nullptr ? ValoresIniciales[(int)ajuste] : Actual->Valores[(int)ajuste];
		}

		static bool NombreValido(String^ s)
		{
			if (String::IsNullOrWhiteSpace(s) || s->Length > 24) return false;
			for each (wchar_t c in s) if (Char::IsControl(c)) return false;
			return true;
		}

	private:
		static initonly cli::array<int>^ ValoresIniciales = gcnew cli::array<int>{3, 4, 3, 3, 5, 12};
	};

	public enum class ResultadoPartida : Byte { Salida, Derrota, Completada, Capitulo };

	public ref class RegistroPuntaje sealed
	{
	public:
		String^ Jugador;
		int Puntos;
		int Capitulo;
		ResultadoPartida Resultado;
		DateTime FechaUtc;
	};

	public ref class ArchivosJuego sealed
	{
	private:
		String^ carpeta;
		initonly UTF8Encoding^ utf8 = gcnew UTF8Encoding(false, true);
		literal int Version = 1;
		literal unsigned int Magic = 0x43534752;
		literal int MaxRegistros = 20000;
		bool tuvoParametros;
		bool tuvoPuntajes;

		static void GuardarAtomico(String^ ruta, cli::array<Byte>^ contenido)
		{
			Directory::CreateDirectory(Path::GetDirectoryName(ruta));
			String^ temporal = ruta + "." + Guid::NewGuid().ToString("N") + ".tmp";
			try
			{
				FileStream^ archivo = File::Open(temporal, FileMode::CreateNew, FileAccess::Write, FileShare::None);
				try { archivo->Write(contenido, 0, contenido->Length); archivo->Flush(true); }
				finally { delete archivo; }
				if (File::Exists(ruta)) File::Replace(temporal, ruta, nullptr);
				else File::Move(temporal, ruta);
			}
			finally { if (File::Exists(temporal)) File::Delete(temporal); }
		}

		static cli::array<Byte>^ Huella(cli::array<Byte>^ contenido, int longitud)
		{
			SHA256^ sha = SHA256::Create();
			try { return sha->ComputeHash(contenido, 0, longitud); }
			finally { delete sha; }
		}

		static cli::array<Byte>^ LeerLimitado(String^ ruta, int maximo)
		{
			FileStream^ archivo = File::Open(ruta, FileMode::Open, FileAccess::Read, FileShare::Read | FileShare::Delete);
			try
			{
				if (archivo->Length > maximo) throw gcnew InvalidDataException(L"El tamaño del archivo excede el formato esperado.");
				auto datos = gcnew cli::array<Byte>((int)archivo->Length);
				int inicio = 0;
				while (inicio < datos->Length)
				{
					int n = archivo->Read(datos, inicio, datos->Length - inicio);
					if (n == 0) throw gcnew EndOfStreamException();
					inicio += n;
				}
				return datos;
			}
			finally { delete archivo; }
		}

		static Mutex^ Bloquear()
		{
			Mutex^ bloqueo = gcnew Mutex(false, L"Local\\RebelionEnLaGranjaArchivos");
			try
			{
				if (!bloqueo->WaitOne(2000)) throw gcnew IOException(L"Los archivos están ocupados por otra partida.");
			}
			catch (System::Threading::AbandonedMutexException^) {}
			catch (Exception^) { delete bloqueo; throw; }
			return bloqueo;
		}

		static void Desbloquear(Mutex^ bloqueo) { bloqueo->ReleaseMutex(); delete bloqueo; }

		void EscribirParametros(ParametrosJuego^ datos)
		{
			if (!ParametrosJuego::NombreValido(datos->Jugador))
				throw gcnew InvalidDataException(L"El nombre debe tener entre 1 y 24 caracteres.");
			auto texto = gcnew StringBuilder();
			texto->AppendLine(L"# Configuración de Rebelión en la granja. Se carga al abrir el juego y al iniciar cada partida.");
			texto->AppendLine(L"VERSION=1");
			texto->Append(L"JUGADOR=")->AppendLine(datos->Jugador);
			for (int i = 0; i < ParametrosJuego::Claves->Length; ++i)
			{
				int valor = datos->Valores[i];
				if (valor < ParametrosJuego::Minimos[i] || valor > ParametrosJuego::Maximos[i])
					throw gcnew InvalidDataException(L"Valor fuera de rango en " + ParametrosJuego::Claves[i] + L".");
				texto->Append(ParametrosJuego::Claves[i])->Append(L'=')->AppendLine(valor.ToString(CultureInfo::InvariantCulture));
			}
			GuardarAtomico(RutaParametros, utf8->GetBytes(texto->ToString()));
			tuvoParametros = true;
		}

		static void ValidarPuntaje(RegistroPuntaje^ fila)
		{
			if (!ParametrosJuego::NombreValido(fila->Jugador) || fila->Puntos < 0 || fila->Puntos > 600 ||
				fila->Capitulo < 1 || fila->Capitulo > 3 || (Byte)fila->Resultado > (Byte)ResultadoPartida::Capitulo ||
				fila->FechaUtc.Year < 2000 || fila->FechaUtc.Kind != DateTimeKind::Utc)
				throw gcnew InvalidDataException(L"Hay un registro de puntaje con valores inválidos.");
		}

		List<RegistroPuntaje^>^ LeerPuntajes()
		{
			auto datos = LeerLimitado(RutaPuntajes, 6 * 1024 * 1024);
			int longitud = datos->Length - 32;
			if (longitud < 12) throw gcnew InvalidDataException(L"El encabezado de puntajes está incompleto.");
			auto digest = Huella(datos, longitud);
			for (int i = 0; i < digest->Length; ++i)
				if (digest[i] != datos[longitud + i]) throw gcnew InvalidDataException(L"La comprobación de integridad de puntajes falló.");

			auto flujo = gcnew MemoryStream(datos, 0, longitud, false);
			auto lector = gcnew BinaryReader(flujo, utf8);
			try
			{
				if (lector->ReadUInt32() != Magic || lector->ReadInt32() != Version)
					throw gcnew InvalidDataException(L"El formato de puntajes no es reconocido.");
				int cantidad = lector->ReadInt32();
				if (cantidad < 0 || cantidad > MaxRegistros)
					throw gcnew InvalidDataException(L"La cantidad de registros no es válida.");
				auto lista = gcnew List<RegistroPuntaje^>(cantidad);
				for (int i = 0; i < cantidad; ++i)
				{
					auto fila = gcnew RegistroPuntaje();
					fila->Jugador = lector->ReadString();
					fila->Puntos = lector->ReadInt32();
					fila->Capitulo = lector->ReadByte();
					fila->Resultado = (ResultadoPartida)lector->ReadByte();
					fila->FechaUtc = DateTime(lector->ReadInt64(), DateTimeKind::Utc);
					ValidarPuntaje(fila);
					lista->Add(fila);
				}
				if (flujo->Position != flujo->Length) throw gcnew InvalidDataException(L"El archivo de puntajes contiene datos sobrantes.");
				return lista;
			}
			finally { delete lector; }
		}

		void EscribirPuntajes(List<RegistroPuntaje^>^ lista)
		{
			if (lista->Count > MaxRegistros) throw gcnew IOException(L"El archivo de puntajes alcanzó su capacidad.");
			auto flujo = gcnew MemoryStream();
			auto escritor = gcnew BinaryWriter(flujo, utf8, true);
			try
			{
				escritor->Write((UInt32)Magic);
				escritor->Write((Int32)Version);
				escritor->Write(lista->Count);
				for each (RegistroPuntaje^ fila in lista)
				{
					escritor->Write(fila->Jugador);
					escritor->Write(fila->Puntos);
					escritor->Write((Byte)fila->Capitulo);
					escritor->Write((Byte)fila->Resultado);
					escritor->Write(fila->FechaUtc.Ticks);
				}
				escritor->Flush();
				auto contenido = flujo->ToArray();
				auto digest = Huella(contenido, contenido->Length);
				flujo->Write(digest, 0, digest->Length);
				GuardarAtomico(RutaPuntajes, flujo->ToArray());
			}
			finally { delete escritor; delete flujo; }
		}

	public:
		explicit ArchivosJuego(String^ carpeta) { this->carpeta = carpeta; }

		property String^ RutaParametros { String^ get() { return Path::Combine(carpeta, L"PARAMETERS.txt"); } }
		property String^ RutaPuntajes { String^ get() { return Path::Combine(carpeta, L"SCORES.bin"); } }

		ParametrosJuego^ CargarParametros(bool reescribir)
		{
			auto bloqueo = Bloquear();
			try
			{
				auto datos = gcnew ParametrosJuego();
				if (!File::Exists(RutaParametros))
				{
					if (tuvoParametros) throw gcnew FileNotFoundException(L"PARAMETERS.txt desapareció durante la sesión.", RutaParametros);
					EscribirParametros(datos);
					return datos;
				}
				tuvoParametros = true;

				String^ texto = utf8->GetString(LeerLimitado(RutaParametros, 4096))->TrimStart(gcnew cli::array<wchar_t>{0xfeff});
				auto campos = gcnew Dictionary<String^, String^>(StringComparer::OrdinalIgnoreCase);
				auto lector = gcnew StringReader(texto);
				try
				{
					for (String^ linea = lector->ReadLine(); linea != nullptr; linea = lector->ReadLine())
					{
						linea = linea->Trim();
						if (linea->Length == 0 || linea->StartsWith(L"#")) continue;
						int igual = linea->IndexOf(L'=');
						if (igual <= 0) throw gcnew InvalidDataException(L"Se esperaba una línea CLAVE=VALOR.");
						String^ clave = linea->Substring(0, igual)->Trim();
						if (campos->ContainsKey(clave)) throw gcnew InvalidDataException(L"Campo repetido: " + clave);
						campos->Add(clave, linea->Substring(igual + 1)->Trim());
					}
				}
				finally { delete lector; }
				String^ version;
				if (!campos->TryGetValue(L"VERSION", version) || version != L"1" ||
					campos->Count != ParametrosJuego::Claves->Length + 2)
					throw gcnew InvalidDataException(L"La versión o el número de campos de configuración es incorrecto.");
				String^ nombre;
				if (!campos->TryGetValue(L"JUGADOR", nombre) || !ParametrosJuego::NombreValido(nombre))
					throw gcnew InvalidDataException(L"JUGADOR debe tener entre 1 y 24 caracteres.");
				datos->Jugador = nombre;
				for (int i = 0; i < ParametrosJuego::Claves->Length; ++i)
				{
					String^ valor;
					int n;
					if (!campos->TryGetValue(ParametrosJuego::Claves[i], valor) ||
						!Int32::TryParse(valor, NumberStyles::None, CultureInfo::InvariantCulture, n) ||
						n < ParametrosJuego::Minimos[i] || n > ParametrosJuego::Maximos[i])
						throw gcnew InvalidDataException(L"Falta el campo o el valor es inválido en " + ParametrosJuego::Claves[i] + L".");
					datos->Valores[i] = n;
				}
				if (reescribir) EscribirParametros(datos);
				return datos;
			}
			finally { Desbloquear(bloqueo); }
		}

		void GuardarParametros(ParametrosJuego^ datos)
		{
			auto bloqueo = Bloquear();
			try { EscribirParametros(datos); }
			finally { Desbloquear(bloqueo); }
		}

		List<RegistroPuntaje^>^ Puntajes(bool reescribir, RegistroPuntaje^ agregar)
		{
			auto bloqueo = Bloquear();
			try
			{
				bool existe = File::Exists(RutaPuntajes);
				if (!existe && tuvoPuntajes)
					throw gcnew FileNotFoundException(L"SCORES.bin desapareció durante la sesión.", RutaPuntajes);
				tuvoPuntajes = existe;
				auto lista = existe ? LeerPuntajes() : gcnew List<RegistroPuntaje^>();
				if (agregar != nullptr) { ValidarPuntaje(agregar); lista->Add(agregar); }
				if (!existe || reescribir || agregar != nullptr) EscribirPuntajes(lista);
				tuvoPuntajes = true;
				return lista;
			}
			finally { Desbloquear(bloqueo); }
		}
	};
}
