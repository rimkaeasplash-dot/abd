#pragma once
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "uincampus/etudiant.hpp"
#include "uincampus/examens/modele.hpp"
#include "uincampus/persistence.hpp"

namespace uin::examens {

// Rôle : garde les données des examens et applique les règles du sujet 5.
// Invariant : pas de doublon ni de référence inconnue ; aucun étudiant, salle ou
// surveillant à deux endroits en même temps.
// Une opération qui lève une exception ne modifie rien.
class GestionExamens {
public:
    // Reprend les étudiants et les UE des données du socle.
    explicit GestionExamens(const DonneesUIN& campus);

    void ajouterSalle(const Salle& salle);
    void ajouterSurveillant(const Surveillant& surveillant);
    void ajouterSession(const std::string& nom, bool rattrapage);
    void inscrire(const std::string& matricule, const std::string& codeUE);
    // Si la liste des salles est vide, elles sont choisies selon le nombre de convoqués.
    void ajouterEpreuve(Epreuve epreuve);
    void supprimerEpreuve(const std::string& id);
    void ajouterSurveillance(const Surveillance& surveillance);
    // Recalcule toutes les surveillances en équilibrant la charge.
    void repartirSurveillances(int parSalle);

    // Étudiants qui doivent composer, par ordre alphabétique.
    [[nodiscard]] std::vector<Etudiant> convoques(const Epreuve& epreuve) const;
    [[nodiscard]] std::vector<Place> placement(const Epreuve& epreuve) const;
    // Place d'un étudiant ; lève ErreurUIN s'il n'est pas convoqué.
    [[nodiscard]] Place convocation(const std::string& epreuve,
                                    const std::string& matricule) const;
    [[nodiscard]] int charge(const std::string& surveillant) const;
    [[nodiscard]] std::string prochainIdentifiant() const;

    [[nodiscard]] std::optional<Etudiant> chercherEtudiant(const std::string& matricule) const;
    [[nodiscard]] std::optional<Salle> chercherSalle(const std::string& code) const;
    [[nodiscard]] std::optional<Surveillant> chercherSurveillant(const std::string& code) const;
    [[nodiscard]] std::optional<Epreuve> chercherEpreuve(const std::string& id) const;
    [[nodiscard]] std::optional<double> chercherNote(const std::string& matricule,
                                                     const std::string& codeUE) const;
    // Inscrit à l'UE : noté dans le socle, ou inscrit dans ce module.
    [[nodiscard]] bool estInscrit(const std::string& matricule, const std::string& codeUE) const;

    [[nodiscard]] const std::vector<Etudiant>& etudiants() const { return etudiants_; }
    [[nodiscard]] const std::vector<std::shared_ptr<const UE>>& ues() const { return ues_; }
    [[nodiscard]] const std::vector<Salle>& salles() const { return salles_; }
    [[nodiscard]] const std::vector<Surveillant>& surveillants() const { return surveillants_; }
    [[nodiscard]] const std::vector<std::unique_ptr<Session>>& sessions() const {
        return sessions_;
    }
    [[nodiscard]] const std::vector<Inscription>& inscriptions() const { return inscriptions_; }
    [[nodiscard]] const std::vector<Epreuve>& epreuves() const { return epreuves_; }
    [[nodiscard]] const std::vector<Surveillance>& surveillances() const { return surveillances_; }

private:
    [[nodiscard]] const Session& session(const std::string& nom) const;
    [[nodiscard]] bool ueConnue(const std::string& code) const;
    [[nodiscard]] bool salleLibre(const std::string& code, const Creneau& creneau) const;
    [[nodiscard]] bool surveillantLibre(const std::string& code, const Creneau& creneau,
                                        const std::vector<Surveillance>& liste) const;
    [[nodiscard]] std::vector<std::string> choisirSalles(const Creneau& creneau,
                                                         std::size_t effectif) const;
    // Aucun étudiant ne doit avoir deux épreuves en même temps.
    void verifierConflits(const Epreuve& epreuve) const;
    // Les salles doivent avoir assez de places pour les convoqués.
    void verifierPlaces(const Epreuve& epreuve) const;

    std::vector<Etudiant> etudiants_;
    // Les UE sont partagées avec le socle : d'où shared_ptr.
    std::vector<std::shared_ptr<const UE>> ues_;
    std::vector<Salle> salles_;
    std::vector<Surveillant> surveillants_;
    // Sessions polymorphes, possédées par cette classe : d'où unique_ptr.
    std::vector<std::unique_ptr<Session>> sessions_;
    std::vector<Inscription> inscriptions_;
    std::vector<Epreuve> epreuves_;
    std::vector<Surveillance> surveillances_;
};

}  // namespace uin::examens
