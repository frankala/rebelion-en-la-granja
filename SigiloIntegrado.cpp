#include "pch.h"
#include "SigiloIntegrado.h"
#include "Nivel3/FrmSigilo.h"

namespace RebelionGranja {
    bool abrirSigiloIntegrado(System::Windows::Forms::Form^ padre,int tramo,System::Action<int>^ guardar) {
        auto ventana=gcnew NivelSigilo::FrmSigilo(tramo,guardar);
        try {
            ventana->ShowDialog(padre);
            return ventana->Derrotado;
        } finally {
            delete ventana;
            Sonido::detener();
        }
    }
}
