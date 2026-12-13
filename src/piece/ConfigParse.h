#pragma once
// =============================================================================
// src/piece/ConfigParse.h — Parseur léger de fichiers texte (zéro STL)
// Utilise uniquement NkString, NkVector et les conversions numériques C.
// =============================================================================
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/Sequential/NkVector.h"

#include <cstdlib>
#include <cstring>

namespace vr47 {

    inline bool EstEspace(char c) {
        return c == ' ' || c == '\t' || c == '\r' || c == '\n';
    }

    inline nkentseu::NkString NettoyerChaine(const char *debut, nkentseu::usize longueur) {
        nkentseu::usize i = 0;
        while (i < longueur && EstEspace(debut[i])) {
            ++i;
        }
        nkentseu::usize j = longueur;
        while (j > i && EstEspace(debut[j - 1])) {
            --j;
        }
        if (j <= i) {
            return nkentseu::NkString();
        }
        return nkentseu::NkString(debut + i, j - i);
    }

    inline void DecouperLignes(const nkentseu::NkString &texte, nkentseu::NkVector<nkentseu::NkString> &lignesOut) {
        lignesOut.Clear();
        const char *s = texte.CStr();
        const nkentseu::usize n = texte.Length();
        nkentseu::usize debut = 0;
        for (nkentseu::usize i = 0; i <= n; ++i) {
            if (i == n || s[i] == '\n') {
                nkentseu::NkString propre = NettoyerChaine(s + debut, i - debut);
                if (!propre.Empty() && propre[0] != '#') {
                    lignesOut.PushBack(propre);
                }
                debut = i + 1;
            }
        }
    }

    inline void DecouperChamps(const nkentseu::NkString &ligne, char separateur,
                               nkentseu::NkVector<nkentseu::NkString> &champsOut) {
        champsOut.Clear();
        const char *s = ligne.CStr();
        const nkentseu::usize n = ligne.Length();
        nkentseu::usize debut = 0;
        for (nkentseu::usize i = 0; i <= n; ++i) {
            if (i == n || s[i] == separateur) {
                champsOut.PushBack(NettoyerChaine(s + debut, i - debut));
                debut = i + 1;
            }
        }
    }

    inline bool LireCleValeur(const nkentseu::NkString &ligne, nkentseu::NkString &cleOut, nkentseu::NkString &valOut) {
        const char *s = ligne.CStr();
        const nkentseu::usize n = ligne.Length();
        for (nkentseu::usize i = 0; i < n; ++i) {
            if (s[i] == '=') {
                cleOut = NettoyerChaine(s, i);
                valOut = NettoyerChaine(s + i + 1, n - i - 1);
                return !cleOut.Empty();
            }
        }
        return false;
    }

    inline nkentseu::float32 LireFlottant(const nkentseu::NkString &s, nkentseu::float32 defaut = 0.f) {
        if (s.Empty()) return defaut;
        char *fin = nullptr;
        const float v = std::strtof(s.CStr(), &fin);
        return (fin == s.CStr()) ? defaut : static_cast<nkentseu::float32>(v);
    }

    inline nkentseu::int32 LireEntier(const nkentseu::NkString &s, nkentseu::int32 defaut = 0) {
        if (s.Empty()) return defaut;
        char *fin = nullptr;
        const long v = std::strtol(s.CStr(), &fin, 10);
        return (fin == s.CStr()) ? defaut : static_cast<nkentseu::int32>(v);
    }

    inline bool ChaineEgale(const nkentseu::NkString &a, const char *b) {
        return std::strcmp(a.CStr(), b) == 0;
    }

} // namespace vr47
