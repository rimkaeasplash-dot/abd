#include "uincampus/examens/gestion.hpp"

#include <algorithm>
#include <format>
#include <utility>

#include "uincampus/erreurs.hpp"

namespace uin::examens {

namespace {

// Ordre alphabétique : nom, puis prénom, puis matricule.
bool avant(const Etudiant& a, const Etudiant& b) {
    if (a.nom() != b.nom()) {
        return a.nom() < b.nom();
    }
    if (a.prenom() != b.prenom()) {
        return a.prenom() < b.prenom();
    }
    return a.matricule() < b.matricule();
}

}  // namespace

GestionExamens::GestionExamens(const DonneesUIN& campus)
    : etudiants_{campus.promotion.etudiants()},
      ues_{campus.semestre.ues().begin(), campus.semestre.ues().end()} {}

// ---------- Ajouts ----------

void GestionExamens::ajouterSalle(const Salle& salle) {
    if (chercherSalle(salle.code())) {
        throw ConflitDonnees{"La salle " + salle.code() + " existe déjà"};
    }
    salles_.push_back(salle);
}

void GestionExamens::ajouterSurveillant(const Surveillant& surveillant) {
    verifierTexte(surveillant.code, "Code de l'enseignant");
    verifierTexte(surveillant.enseignant.nom(), "Nom");
    verifierTexte(surveillant.enseignant.prenom(), "Prénom");
    verifierTexte(surveillant.enseignant.specialite(), "Spécialité");
    if (chercherSurveillant(surveillant.code)) {
        throw ConflitDonnees{"Le code " + surveillant.code + " est déjà utilisé"};
    }
    surveillants_.push_back(surveillant);
}

void GestionExamens::ajouterSession(const std::string& nom, bool rattrapage) {
    for (const auto& s : sessions_) {
        if (s->nom() == nom) {
            throw ConflitDonnees{"La session " + nom + " existe déjà"};
        }
    }
    if (rattrapage) {
        sessions_.push_back(std::make_unique<SessionRattrapage>(nom));
    } else {
        sessions_.push_back(std::make_unique<SessionNormale>(nom));
    }
}

void GestionExamens::inscrire(const std::string& matricule, const std::string& codeUE) {
    if (!chercherEtudiant(matricule)) {
        throw ErreurUIN{"Matricule inconnu : " + matricule};
    }
    if (!ueConnue(codeUE)) {
        throw ErreurUIN{"UE inconnue : " + codeUE};
    }
    if (estInscrit(matricule, codeUE)) {
        throw ConflitDonnees{matricule + " est déjà inscrit à " + codeUE};
    }
    inscriptions_.push_back({matricule, codeUE});
    try {
        for (const Epreuve& e : epreuves_) {
            if (e.codeUE == codeUE) {
                verifierConflits(e);
                verifierPlaces(e);
            }
        }
    } catch (const ErreurUIN&) {
        inscriptions_.pop_back();  // on annule, puis on signale l'erreur
        throw;
    }
}

void GestionExamens::ajouterEpreuve(Epreuve epreuve) {
    verifierTexte(epreuve.id, "Identifiant");
    if (chercherEpreuve(epreuve.id)) {
        throw ConflitDonnees{"L'épreuve " + epreuve.id + " existe déjà"};
    }
    static_cast<void>(session(epreuve.session));  // lève si la session est inconnue
    if (!ueConnue(epreuve.codeUE)) {
        throw ErreurUIN{"UE inconnue : " + epreuve.codeUE};
    }
    for (const Epreuve& autre : epreuves_) {
        if (autre.session == epreuve.session && autre.codeUE == epreuve.codeUE) {
            throw ConflitDonnees{epreuve.codeUE + " a déjà une épreuve dans la session " +
                                 epreuve.session};
        }
    }
    if (convoques(epreuve).empty()) {
        throw ErreurUIN{"Aucun étudiant à convoquer pour " + epreuve.codeUE};
    }
    verifierConflits(epreuve);
    if (epreuve.salles.empty()) {
        epreuve.salles = choisirSalles(epreuve.creneau, convoques(epreuve).size());
    }
    for (auto it = epreuve.salles.begin(); it != epreuve.salles.end(); ++it) {
        if (!chercherSalle(*it)) {
            throw ErreurUIN{"Salle inconnue : " + *it};
        }
        if (std::find(epreuve.salles.begin(), it, *it) != it) {
            throw ConflitDonnees{"Salle citée deux fois : " + *it};
        }
        if (!salleLibre(*it, epreuve.creneau)) {
            throw ConflitDonnees{"La salle " + *it + " est déjà occupée à ce moment"};
        }
    }
    verifierPlaces(epreuve);
    epreuves_.push_back(std::move(epreuve));
}

void GestionExamens::supprimerEpreuve(const std::string& id) {
    if (!chercherEpreuve(id)) {
        throw ErreurUIN{"Épreuve inconnue : " + id};
    }
    std::erase_if(surveillances_, [&id](const Surveillance& s) { return s.epreuve == id; });
    std::erase_if(epreuves_, [&id](const Epreuve& e) { return e.id == id; });
}

// ---------- Places et convocations ----------

void GestionExamens::verifierPlaces(const Epreuve& epreuve) const {
    const std::vector<Etudiant> liste = convoques(epreuve);
    std::size_t places = 0;
    for (const std::string& code : epreuve.salles) {
        places += static_cast<std::size_t>(chercherSalle(code).value().capacite());
    }
    if (places < liste.size()) {
        throw ErreurUIN{std::format("Places insuffisantes : {} convoqués pour {} places",
                                    liste.size(), places)};
    }
}

void GestionExamens::verifierConflits(const Epreuve& epreuve) const {
    const std::vector<Etudiant> liste = convoques(epreuve);
    for (const Epreuve& autre : epreuves_) {
        if (autre.id == epreuve.id || !autre.creneau.chevauche(epreuve.creneau)) {
            continue;
        }
        for (const Etudiant& a : convoques(autre)) {
            for (const Etudiant& b : liste) {
                if (a.matricule() == b.matricule()) {
                    throw ConflitDonnees{std::format(
                        "{} aurait deux épreuves en même temps ({} et {})", a.nomComplet(),
                        autre.codeUE, epreuve.codeUE)};
                }
            }
        }
    }
}

std::vector<std::string> GestionExamens::choisirSalles(const Creneau& creneau,
                                                       std::size_t effectif) const {
    std::vector<Salle> libres;
    for (const Salle& s : salles_) {
        if (salleLibre(s.code(), creneau)) {
            libres.push_back(s);
        }
    }
    // Les plus grandes d'abord : on utilise ainsi moins de salles.
    std::stable_sort(libres.begin(), libres.end(),
                     [](const Salle& a, const Salle& b) { return a.capacite() > b.capacite(); });
    std::vector<std::string> choix;
    std::size_t places = 0;
    for (const Salle& s : libres) {
        if (places >= effectif) {
            break;
        }
        choix.push_back(s.code());
        places += static_cast<std::size_t>(s.capacite());
    }
    if (places < effectif) {
        throw ErreurUIN{std::format(
            "Pas assez de salles libres : {} convoqués, {} places libres", effectif, places)};
    }
    return choix;
}

std::vector<Etudiant> GestionExamens::convoques(const Epreuve& epreuve) const {
    const Session& s = session(epreuve.session);
    std::vector<Etudiant> liste;
    for (const Etudiant& e : etudiants_) {
        const std::string& matricule = e.matricule().texte();
        if (estInscrit(matricule, epreuve.codeUE) &&
            s.estConvocable(chercherNote(matricule, epreuve.codeUE))) {
            liste.push_back(e);
        }
    }
    std::sort(liste.begin(), liste.end(), avant);
    return liste;
}

std::vector<Place> GestionExamens::placement(const Epreuve& epreuve) const {
    const std::vector<Etudiant> liste = convoques(epreuve);
    std::vector<Place> places;
    std::size_t suivant = 0;
    for (const std::string& code : epreuve.salles) {
        const int capacite = chercherSalle(code).value().capacite();
        for (int numero = 1; numero <= capacite && suivant < liste.size(); ++numero) {
            places.push_back({liste[suivant].matricule().texte(), code, numero});
            ++suivant;
        }
    }
    return places;
}

Place GestionExamens::convocation(const std::string& epreuve,
                                  const std::string& matricule) const {
    const std::optional<Epreuve> e = chercherEpreuve(epreuve);
    if (!e) {
        throw ErreurUIN{"Épreuve inconnue : " + epreuve};
    }
    for (const Place& p : placement(*e)) {
        if (p.matricule == matricule) {
            return p;
        }
    }
    throw ErreurUIN{matricule + " n'est pas convoqué à " + e->codeUE};
}

// ---------- Surveillances ----------

void GestionExamens::ajouterSurveillance(const Surveillance& surveillance) {
    const std::optional<Epreuve> e = chercherEpreuve(surveillance.epreuve);
    if (!e ||
        std::find(e->salles.begin(), e->salles.end(), surveillance.salle) == e->salles.end()) {
        throw ErreurUIN{"Surveillance : épreuve ou salle inconnue"};
    }
    if (!chercherSurveillant(surveillance.surveillant)) {
        throw ErreurUIN{"Enseignant inconnu : " + surveillance.surveillant};
    }
    if (!surveillantLibre(surveillance.surveillant, e->creneau, surveillances_)) {
        throw ConflitDonnees{"Surveillant déjà occupé : " + surveillance.surveillant};
    }
    surveillances_.push_back(surveillance);
}

// Algorithme glouton : pour chaque place de surveillant, on prend l'enseignant
// libre qui a le moins de surveillances.
void GestionExamens::repartirSurveillances(int parSalle) {
    if (parSalle <= 0) {
        throw ErreurUIN{"Il faut au moins un surveillant par salle"};
    }
    std::vector<Epreuve> ordre = epreuves_;
    std::stable_sort(ordre.begin(), ordre.end(),
                     [](const Epreuve& a, const Epreuve& b) { return a.creneau < b.creneau; });
    std::vector<Surveillance> nouvelles;  // remplace l'ancienne liste à la fin
    for (const Epreuve& e : ordre) {
        for (const std::string& salle : e.salles) {
            for (int n = 0; n < parSalle; ++n) {
                std::string choisi;
                std::ptrdiff_t minimum = 0;
                for (const Surveillant& s : surveillants_) {
                    if (!surveillantLibre(s.code, e.creneau, nouvelles)) {
                        continue;
                    }
                    const auto total = std::count_if(
                        nouvelles.begin(), nouvelles.end(),
                        [&s](const Surveillance& x) { return x.surveillant == s.code; });
                    if (choisi.empty() || total < minimum) {
                        choisi = s.code;
                        minimum = total;
                    }
                }
                if (choisi.empty()) {
                    throw ErreurUIN{std::format(
                        "Pas assez d'enseignants libres pour l'épreuve {} ({})", e.id, e.codeUE)};
                }
                nouvelles.push_back({e.id, salle, choisi});
            }
        }
    }
    surveillances_ = std::move(nouvelles);
}

int GestionExamens::charge(const std::string& surveillant) const {
    return static_cast<int>(std::count_if(
        surveillances_.begin(), surveillances_.end(),
        [&surveillant](const Surveillance& s) { return s.surveillant == surveillant; }));
}

bool GestionExamens::surveillantLibre(const std::string& code, const Creneau& creneau,
                                      const std::vector<Surveillance>& liste) const {
    for (const Surveillance& s : liste) {
        if (s.surveillant == code &&
            chercherEpreuve(s.epreuve).value().creneau.chevauche(creneau)) {
            return false;
        }
    }
    return true;
}

bool GestionExamens::salleLibre(const std::string& code, const Creneau& creneau) const {
    for (const Epreuve& e : epreuves_) {
        if (e.creneau.chevauche(creneau) &&
            std::find(e.salles.begin(), e.salles.end(), code) != e.salles.end()) {
            return false;
        }
    }
    return true;
}

// ---------- Recherches ----------

const Session& GestionExamens::session(const std::string& nom) const {
    for (const auto& s : sessions_) {
        if (s->nom() == nom) {
            return *s;
        }
    }
    throw ErreurUIN{"Session inconnue : " + nom};
}

bool GestionExamens::ueConnue(const std::string& code) const {
    return std::any_of(ues_.begin(), ues_.end(),
                       [&code](const auto& u) { return u->code() == code; });
}

std::string GestionExamens::prochainIdentifiant() const {
    int numero = 1;
    while (chercherEpreuve("E" + std::to_string(numero))) {
        ++numero;
    }
    return "E" + std::to_string(numero);
}

std::optional<Etudiant> GestionExamens::chercherEtudiant(const std::string& matricule) const {
    for (const Etudiant& e : etudiants_) {
        if (e.matricule().texte() == matricule) {
            return e;
        }
    }
    return std::nullopt;
}

std::optional<Salle> GestionExamens::chercherSalle(const std::string& code) const {
    for (const Salle& s : salles_) {
        if (s.code() == code) {
            return s;
        }
    }
    return std::nullopt;
}

std::optional<Surveillant> GestionExamens::chercherSurveillant(const std::string& code) const {
    for (const Surveillant& s : surveillants_) {
        if (s.code == code) {
            return s;
        }
    }
    return std::nullopt;
}

std::optional<Epreuve> GestionExamens::chercherEpreuve(const std::string& id) const {
    for (const Epreuve& e : epreuves_) {
        if (e.id == id) {
            return e;
        }
    }
    return std::nullopt;
}

std::optional<double> GestionExamens::chercherNote(const std::string& matricule,
                                                   const std::string& codeUE) const {
    const std::optional<Etudiant> etudiant = chercherEtudiant(matricule);
    if (etudiant) {
        for (const ResultatUE& r : etudiant->resultats()) {
            if (r.ue->code() == codeUE) {
                return r.note.valeur();
            }
        }
    }
    return std::nullopt;
}

bool GestionExamens::estInscrit(const std::string& matricule, const std::string& codeUE) const {
    if (chercherNote(matricule, codeUE)) {
        return true;
    }
    return std::any_of(inscriptions_.begin(), inscriptions_.end(), [&](const Inscription& i) {
        return i.matricule == matricule && i.codeUE == codeUE;
    });
}

}  // namespace uin::examens
