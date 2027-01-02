#include "uincampus/examens/creneau.hpp"

#include <format>

#include "uincampus/erreurs.hpp"
#include "uincampus/saisie.hpp"

namespace uin::examens {

namespace {

// Convertit une suite de chiffres ; -1 si ce n'en est pas une.
int chiffres(std::string_view texte) {
    if (texte.empty() || texte.find_first_not_of("0123456789") != std::string_view::npos) {
        return -1;
    }
    return versEntier(texte).value_or(-1);
}

int joursDansMois(int annee, int mois) {
    if (mois == 2) {
        const bool bissextile = (annee % 4 == 0 && annee % 100 != 0) || annee % 400 == 0;
        return bissextile ? 29 : 28;
    }
    return (mois == 4 || mois == 6 || mois == 9 || mois == 11) ? 30 : 31;
}

}  // namespace

bool dateValide(std::string_view date) {
    if (date.size() != 10 || date[4] != '-' || date[7] != '-') {
        return false;
    }
    const int annee = chiffres(date.substr(0, 4));
    const int mois = chiffres(date.substr(5, 2));
    const int jour = chiffres(date.substr(8, 2));
    return annee > 0 && mois >= 1 && mois <= 12 && jour >= 1 && jour <= joursDansMois(annee, mois);
}

std::optional<int> minutesDepuisHeure(std::string_view heure) {
    const auto separation = heure.find(':');
    if (separation == std::string_view::npos || separation > 2 || heure.size() != separation + 3) {
        return std::nullopt;
    }
    const int h = chiffres(heure.substr(0, separation));
    const int m = chiffres(heure.substr(separation + 1));
    if (h < 0 || h > 23 || m < 0 || m > 59) {
        return std::nullopt;
    }
    return h * 60 + m;
}

Creneau::Creneau(const std::string& date, const std::string& heure, int duree)
    : date_{date}, duree_{duree} {
    if (!dateValide(date)) {
        throw ErreurUIN{"Date invalide : " + date + " (format AAAA-MM-JJ)"};
    }
    const std::optional<int> debut = minutesDepuisHeure(heure);
    if (!debut) {
        throw ErreurUIN{"Heure invalide : " + heure + " (format HH:MM)"};
    }
    debut_ = *debut;
    if (duree <= 0 || duree > 24 * 60 - debut_) {
        throw ErreurUIN{"Durée invalide : l'épreuve doit finir le jour même"};
    }
}

std::string Creneau::heure() const { return std::format("{:02}:{:02}", debut_ / 60, debut_ % 60); }

bool Creneau::chevauche(const Creneau& autre) const {
    return date_ == autre.date_ && debut_ < autre.debut_ + autre.duree_ &&
           autre.debut_ < debut_ + duree_;
}

bool Creneau::operator<(const Creneau& autre) const {
    if (date_ != autre.date_) {
        return date_ < autre.date_;
    }
    return debut_ < autre.debut_;
}

std::ostream& operator<<(std::ostream& sortie, const Creneau& creneau) {
    return sortie << creneau.date() << " à " << creneau.heure() << " (" << creneau.duree()
                  << " min)";
}

}  // namespace uin::examens
