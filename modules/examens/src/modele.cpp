#include "uincampus/examens/modele.hpp"

#include <format>

#include "uincampus/erreurs.hpp"

namespace uin::examens {

void verifierTexte(std::string_view texte, std::string_view champ) {
    if (texte.find_first_not_of(" \t") == std::string_view::npos ||
        texte.find_first_of(";|\r\n") != std::string_view::npos) {
        throw ErreurUIN{std::format("{} : texte vide ou contenant ; ou |", champ)};
    }
}

Salle::Salle(std::string code, int capacite) : code_{std::move(code)}, capacite_{capacite} {
    verifierTexte(code_, "Code de la salle");
    if (capacite_ <= 0) {
        throw ErreurUIN{"La capacité d'une salle doit être supérieure à 0"};
    }
}

Session::Session(std::string nom) : nom_{std::move(nom)} { verifierTexte(nom_, "Nom de session"); }

bool SessionRattrapage::estConvocable(std::optional<double> note) const {
    return !note.has_value() || *note < 10.0;
}

}  // namespace uin::examens
