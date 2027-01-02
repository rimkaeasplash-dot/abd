// Programme de vérification : chaque cas affiche son résultat.
#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <functional>
#include <print>
#include <string_view>

#include "uincampus/erreurs.hpp"
#include "uincampus/examens/fichiers.hpp"

using namespace uin::examens;

namespace {

uin::DonneesUIN campus() {
    uin::DonneesUIN d{uin::Semestre{"S3"}, uin::Promotion{"B2"},
                      uin::Enseignant{{"Issa", "Omar"}, uin::Grade::Assistant, "Info"},
                      uin::Administratif{{"Ali", "Sani"}, "Scolarité", "Agent"},
                      uin::Matricule::Generateur{2026, 3}};
    d.semestre.ajouterUE({"INF1", "Algorithmique", 4});
    d.semestre.ajouterUE({"INF2", "Réseaux", 3});
    d.promotion.inscrire(uin::Etudiant{
        {.matricule = uin::Matricule{"UIN-2026-001"}, .nom = "Moussa", .prenom = "Ali"}});
    d.promotion.inscrire(uin::Etudiant{
        {.matricule = uin::Matricule{"UIN-2026-002"}, .nom = "Abdou", .prenom = "Aicha"}});
    d.promotion.inscrire(uin::Etudiant{
        {.matricule = uin::Matricule{"UIN-2026-003"}, .nom = "Saley", .prenom = "Mariama"}});
    return d;
}

// Deux étudiants inscrits à INF1, un seul à INF2, le troisième à rien.
GestionExamens exemple() {
    GestionExamens g{campus()};
    g.ajouterSurveillant({"P1", {{"Issa", "Omar"}, uin::Grade::Assistant, "Info"}});
    g.ajouterSurveillant({"P2", {{"Sani", "Fati"}, uin::Grade::Professeur, "Réseaux"}});
    g.ajouterSalle({"A1", 2});
    g.ajouterSalle({"B1", 1});
    g.ajouterSession("Janvier", false);
    g.inscrire("UIN-2026-001", "INF1");
    g.inscrire("UIN-2026-002", "INF1");
    g.inscrire("UIN-2026-001", "INF2");
    g.ajouterEpreuve({"E1", "Janvier", "INF1", Creneau{"2027-02-01", "08:00", 120}, {"A1"}});
    return g;
}

// Vrai si l'action est bien refusée par une erreur métier.
bool refuse(const std::function<void()>& action) {
    try {
        action();
    } catch (const uin::ErreurUIN&) {
        return true;
    }
    return false;
}

bool verifier(std::string_view nom, bool resultat) {
    std::println("{} {}", resultat ? "[OK]   " : "[ECHEC]", nom);
    return resultat;
}

}  // namespace

int main() {
    GestionExamens g = exemple();
    const Epreuve e1 = g.chercherEpreuve("E1").value();
    int echecs = 0;
    const auto cas = [&echecs](std::string_view nom, bool resultat) {
        echecs += verifier(nom, resultat) ? 0 : 1;
    };

    cas("salle juste suffisante", g.placement(e1).size() == 2);
    cas("ordre alphabétique", g.placement(e1).front().matricule == "UIN-2026-002");
    cas("conflit d'épreuves d'un étudiant refusé", refuse([&g] {
            g.ajouterEpreuve(
                {"E2", "Janvier", "INF2", Creneau{"2027-02-01", "09:00", 60}, {"B1"}});
        }));
    cas("convocation sans inscription refusée",
        refuse([&g] { static_cast<void>(g.convocation("E1", "UIN-2026-003")); }));
    cas("date impossible refusée", refuse([] { Creneau{"2027-02-30", "08:00", 60}; }));

    g.ajouterEpreuve({"E2", "Janvier", "INF2", Creneau{"2027-02-01", "10:00", 60}, {"B1"}});
    cas("épreuves qui se suivent acceptées", g.epreuves().size() == 2);

    g.repartirSurveillances(1);
    cas("équité : écart d'au plus 1", std::abs(g.charge("P1") - g.charge("P2")) <= 1);
    cas("trop de surveillants : refusé", refuse([&g] { g.repartirSurveillances(3); }));
    cas("après un refus, rien n'a changé", g.surveillances().size() == 2);

    const auto dossier = std::filesystem::temp_directory_path() / "uin_examens_verification";
    sauvegarderExamens(g, dossier);
    const GestionExamens relu = chargerExamens(campus(), dossier);
    cas("aller-retour par fichier",
        relu.epreuves().size() == 2 && relu.surveillances().size() == 2 &&
            relu.inscriptions().size() == 3 && relu.surveillants().size() == 2);
    std::filesystem::remove_all(dossier);

    std::println("{} échec(s)", echecs);
    return echecs == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
