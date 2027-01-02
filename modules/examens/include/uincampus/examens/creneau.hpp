#pragma once
#include <optional>
#include <ostream>
#include <string>
#include <string_view>

namespace uin::examens {

// Vrai si le texte est une date existante au format AAAA-MM-JJ.
[[nodiscard]] bool dateValide(std::string_view date);

// « 08:30 » ou « 8:30 » -> minutes depuis minuit ; rien si l'heure est fausse.
[[nodiscard]] std::optional<int> minutesDepuisHeure(std::string_view heure);

// Rôle : le moment d'une épreuve (objet valeur).
// Invariant : date existante, durée > 0, l'épreuve finit le jour même.
class Creneau {
public:
    Creneau(const std::string& date, const std::string& heure, int duree);

    [[nodiscard]] const std::string& date() const { return date_; }
    [[nodiscard]] std::string heure() const;
    [[nodiscard]] int duree() const { return duree_; }
    [[nodiscard]] bool chevauche(const Creneau& autre) const;

    bool operator==(const Creneau& autre) const = default;
    bool operator<(const Creneau& autre) const;

private:
    std::string date_;
    int debut_{0};  // minutes depuis minuit
    int duree_;
};

std::ostream& operator<<(std::ostream& sortie, const Creneau& creneau);

}  // namespace uin::examens
