#pragma once
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "uincampus/enseignant.hpp"
#include "uincampus/examens/creneau.hpp"

namespace uin::examens {

// Refuse un texte vide ou qui casserait le format CSV (';', '|', retour à la ligne).
void verifierTexte(std::string_view texte, std::string_view champ);

// Rôle : une salle d'examen.
// Invariant : code valide, capacité > 0.
class Salle {
public:
    Salle(std::string code, int capacite);
    [[nodiscard]] const std::string& code() const { return code_; }
    [[nodiscard]] int capacite() const { return capacite_; }

private:
    std::string code_;
    int capacite_;
};

// Rôle : une session d'examens (classe de base abstraite).
// Invariant : nom valide.
class Session {
public:
    explicit Session(std::string nom);
    virtual ~Session() = default;
    Session(const Session&) = delete;
    Session& operator=(const Session&) = delete;

    [[nodiscard]] const std::string& nom() const { return nom_; }
    [[nodiscard]] virtual std::string type() const = 0;
    // Qui doit composer ? La note est absente si l'étudiant n'a pas été noté.
    [[nodiscard]] virtual bool estConvocable(std::optional<double> note) const = 0;

private:
    std::string nom_;
};

// Rôle : session normale, tous les inscrits composent.
// Invariant : celui de Session.
class SessionNormale : public Session {
public:
    using Session::Session;
    [[nodiscard]] std::string type() const override { return "normale"; }
    [[nodiscard]] bool estConvocable(std::optional<double>) const override { return true; }
};

// Rôle : rattrapage, pour les notes sous 10 ou les étudiants sans note.
// Invariant : celui de Session.
class SessionRattrapage : public Session {
public:
    using Session::Session;
    [[nodiscard]] std::string type() const override { return "rattrapage"; }
    [[nodiscard]] bool estConvocable(std::optional<double> note) const override;
};

// Rôle : un enseignant du socle, avec le code que ce module lui donne.
// Invariant (vérifié par GestionExamens) : code unique.
struct Surveillant {
    std::string code;
    Enseignant enseignant;
};

// Rôle : l'épreuve d'une UE pendant une session.
// Invariant (vérifié par GestionExamens) : session et UE connues, salles libres.
struct Epreuve {
    std::string id;
    std::string session;
    std::string codeUE;
    Creneau creneau;
    std::vector<std::string> salles;
};

// Rôle : un étudiant inscrit à une UE. Invariant : pas de doublon.
struct Inscription {
    std::string matricule;
    std::string codeUE;
};

// Rôle : un enseignant surveille une salle pendant une épreuve.
// Invariant : un enseignant n'est jamais à deux endroits en même temps.
struct Surveillance {
    std::string epreuve;
    std::string salle;
    std::string surveillant;
};

// Rôle : la place d'un étudiant. Invariant : 1 <= numero <= capacité de la salle.
struct Place {
    std::string matricule;
    std::string salle;
    int numero;
};

}  // namespace uin::examens
