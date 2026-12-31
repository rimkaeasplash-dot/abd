#pragma once
#include "uincampus/matricule.hpp"
#include "uincampus/note.hpp"
#include "uincampus/personne.hpp"
#include "uincampus/regles.hpp"
#include "uincampus/ue.hpp"
#include <initializer_list>
#include <string>
#include <vector>
namespace uin {
/// Identité civile d'un étudiant (agrégat : à initialiser avec les
/// initialiseurs désignés).
struct Identite {
  Matricule matricule;
  std::string nom;
  std::string prenom;
};
/// Note obtenue par un étudiant dans une UE.
struct ResultatUE {
  UE ue;
  Note note;
};
/// Étudiant inscrit à l'UIN.
/// Invariants : matricule, nom et prénom non vides ; au plus un résultat par
/// code d'UE.
class Etudiant : public Personne {
public:
  /// @throws std::invalid_argument si le nom ou le prénom est vide
  explicit Etudiant(Identite identite);

  /// Étudiant et ses premiers résultats (un résultat en double remplace le
  /// précédent).
  /// @throws std::invalid_argument si l'identité est invalide
  Etudiant(Identite identite, std::initializer_list<ResultatUE> resultats);

  [[nodiscard]] const Matricule &matricule() const { return matricule_; }
  // nom(), prenom(), nomComplet() : hérités de Personne
  // enregistrerResultat, resultats, aDesResultats, moyenne, creditsObtenus,
  // creditsInscrits, mention, meilleurResultat : inchangés

  /// Enregistre la note obtenue dans une UE (remplace la note si l'UE est déjà
  /// présente).
  void enregistrerResultat(UE ue, Note note);

  [[nodiscard]] const std::vector<ResultatUE> &resultats() const {
    return resultats_;
  }
  [[nodiscard]] bool aDesResultats() const { return !resultats_.empty(); }
  /// Résultat dont la note est la plus haute (le premier en cas d'égalité).
  /// @pre aDesResultats()
  [[nodiscard]] const ResultatUE &meilleurResultat() const;
  /// Moyenne pondérée par les coefficients des UE.
  /// @pre aDesResultats()
  [[nodiscard]] double moyenne() const;
  /// Somme des crédits des UE validées.
  [[nodiscard]] int creditsObtenus() const;
  /// Somme des crédits de toutes les UE présentes dans les résultats.
  [[nodiscard]] int creditsInscrits() const;
  /// @pre aDesResultats()
  [[nodiscard]] Mention mention() const;

private:
  Matricule matricule_;
  std::vector<ResultatUE> resultats_;
};
} // namespace uin