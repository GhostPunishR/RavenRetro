package io.github.corvussoftware.corvusretro

import android.view.Surface

/**
 * Appels bloquants hors du fil principal. Le moniteur de cet objet protège le registre natif.
 * Une session naît en pause. L'appelant doit la fermer une fois, même après une erreur de rendu.
 * Commandes : 0 succès, -1 identifiant invalide, -2 fenêtre indisponible, -3 présentation échouée,
 * -4 échec du contrôle du cœur.
 */
internal object SyntheticHost {
    init {
        System.loadLibrary("corvusretro")
    }

    /** Identifiant opaque strictement positif, ou 0 si le registre est plein. */
    @Synchronized external fun create(): Long
    @Synchronized external fun setRunning(id: Long, running: Boolean): Int

    /** 0 en pause, 1 active ou -1 si la session n'existe plus. */
    @Synchronized external fun state(id: Long): Int

    @Synchronized external fun frame(id: Long): Long

    /** Surface empruntée pour cet appel seulement, y compris pour rafraîchir l'image en pause. */
    @Synchronized external fun render(id: Long, surface: Surface): Int
    @Synchronized external fun close(id: Long): Int
}
