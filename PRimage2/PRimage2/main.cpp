// PRimage2 - Diplodocus : VERSION EXPLIQUEE LIGNE PAR LIGNE
// Les commentaires expliquent le code original sans changer sa logique.

#include <cstdio> // Permet d’ouvrir des fichiers et d’afficher des messages avec fopen/fprintf.
#include <cstdlib> // Fournit exit() pour arrêter le programme.
#include <cmath> // Fournit sin() et cos() pour les calculs géométriques.
#include <vector> // Fournit un tableau dynamique pour stocker les pixels JPEG.
#include <GL/freeglut.h> // Charge les fonctions OpenGL/GLUT pour la fenêtre, le clavier et le rendu.
#include <GL/glu.h> // Charge GLU, utilisé pour la caméra et la projection.
#include <jpeglib.h> // Charge libjpeg pour décoder les images JPEG.

const float PI = 3.14159265f; // Constante pi utilisée dans les angles en radians.
const int NM = 24; // Nombre de divisions horizontales de la sphère (méridiens).
const int NP = 16; // Nombre de divisions verticales de la sphère (parallèles).

struct Point // Structure regroupant les coordonnees d’un point.
{
    float x, y, z; // Coordonnées 3D d’un sommet.
};

Point sphere[NP + 1][NM + 1]; // Grille des sommets : +1 pour fermer les bords des divisions.


float distanceCamera = 7.0f; // Distance entre la caméra et le centre de la scène.
float azimut = 15.0f; // Angle horizontal de la caméra, en degrés.
float elevation = 15.0f; // Angle vertical de la caméra, en degrés.

float angleQueue = 0.0f; // Angle animé de la queue.
float angleMachoire = 0.0f; // Angle actuel d’ouverture de la mâchoire.
bool ouvrirBouche = false; // Indique si la mâchoire doit s’ouvrir.
bool modeFilDeFer = false; // Indique si les triangles du dinosaure sont affichés en contours.
int tempsPrecedent = 0; // Mémorise l’instant de la dernière mise à jour de l’animation.

// FONCTION radians : Convertit un angle en degrés vers les radians.
float radians(float degres)
{
    return degres * PI / 180.0f; // Formule de conversion : radians = degrés × pi / 180.
}

// FONCTION chargerTextureJPEG : Lit un JPEG, décompresse ses pixels et crée une texture OpenGL.
GLuint chargerTextureJPEG(const char* nom)
{
    FILE* fichier = std::fopen(nom, "rb"); // Ouvre l’image en mode binaire pour la lecture.
    if (fichier == nullptr) // Teste si le fichier est introuvable.
    {
        std::fprintf(stderr, "Image introuvable : %s\n", nom); // Affiche le nom de l’image manquante dans la console d’erreurs.
        std::fprintf(stderr, "Verifie le nom et le dossier de lancement.\n"); // Donne une piste pour corriger le chemin du fichier.
        std::exit(EXIT_FAILURE); // Arrête le programme si le chargement ne peut pas continuer.
    }

    jpeg_decompress_struct image; // Structure contenant l’état du décodeur JPEG.
    jpeg_error_mgr erreur; // Structure de gestion des erreurs JPEG.
    image.err = jpeg_std_error(&erreur); // Associe le gestionnaire d’erreurs à l’image.
    jpeg_create_decompress(&image); // Initialise le décodeur JPEG.
    jpeg_stdio_src(&image, fichier); // Indique le fichier source à décoder.
    jpeg_read_header(&image, TRUE); // Lit l’en-tête JPEG, notamment les dimensions.
    image.out_color_space = JCS_RGB; // Demande une sortie en trois composantes rouge, vert et bleu.
    jpeg_start_decompress(&image); // Démarre la décompression des pixels.

    int largeur = static_cast<int>(image.output_width); // Récupère la largeur de l’image.
    int hauteur = static_cast<int>(image.output_height); // Récupère la hauteur de l’image.
    size_t tailleLigne = static_cast<size_t>(largeur) * 3; // Chaque ligne occupe largeur × 3 octets (RGB).
    std::vector<unsigned char> pixels(tailleLigne * hauteur); // Réserve la mémoire pour tous les pixels de l’image.

    while (image.output_scanline < image.output_height) // Continue tant que toutes les lignes JPEG ne sont pas lues.
    {
        int y = static_cast<int>(image.output_scanline); // Repère la ligne JPEG en cours.
        JSAMPROW ligne = pixels.data() + (hauteur - 1 - y) * tailleLigne; // Stocke la ligne en inversant l’axe vertical pour OpenGL.
        jpeg_read_scanlines(&image, &ligne, 1); // Décompresse une ligne de pixels.
    }

    jpeg_finish_decompress(&image); // Termine proprement le décodage JPEG.
    jpeg_destroy_decompress(&image); // Libère les ressources internes de libjpeg.
    std::fclose(fichier); // Ferme le fichier image.

    GLuint texture; // Déclare l’identifiant OpenGL qui représentera la texture.
    glGenTextures(1, &texture); // Demande à OpenGL de créer un identifiant de texture.
    glBindTexture(GL_TEXTURE_2D, texture); // Sélectionne cette texture 2D pour la configurer.
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1); // Autorise des lignes de pixels sans alignement supplémentaire.

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); // Lisse la texture lorsqu’elle apparaît plus petite.
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); // Lisse la texture lorsqu’elle apparaît agrandie.
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT); // Répète la texture horizontalement si u dépasse [0,1].
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT); // Répète la texture verticalement si v dépasse [0,1].

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, largeur, hauteur, 0, // Commence le transfert de l’image RGB vers la mémoire OpenGL.
                 GL_RGB, GL_UNSIGNED_BYTE, pixels.data()); // Précise le format des pixels et l’adresse du tableau source.

    return texture; // Renvoie l’identifiant pour réutiliser la texture dans la scène.
}

// FONCTION creerSphere : Calcule une sphère paramétrique en remplissant la grille sphere.
void creerSphere()
{
    for (int i = 0; i <= NP; i++) // Parcourt les lignes de latitude, pôles inclus.
    {
        float latitude = -PI / 2 + PI * i / NP; // Fait varier la latitude du pôle Sud au pôle Nord.

        for (int j = 0; j <= NM; j++) // Parcourt les méridiens, avec répétition du premier pour fermer la sphère.
        {
            float longitude = 2 * PI * j / NM; // Fait un tour complet de 0 à 2 pi.

            sphere[i][j].x = std::cos(latitude) * std::cos(longitude); // Calcule la coordonnée X sur la sphère unité.
            sphere[i][j].y = std::sin(latitude); // Calcule la hauteur Y sur la sphère unité.
            sphere[i][j].z = std::cos(latitude) * std::sin(longitude); // Calcule la coordonnée Z sur la sphère unité.
        }
    }
}

// FONCTION envoyerSommet : Transmet à OpenGL les coordonnées UV, la normale et la position d’un sommet.
void envoyerSommet(int i, int j)
{
    const Point& p = sphere[i][j]; // Accède au sommet déjà calculé sans le recopier.

    float u = static_cast<float>(j) / NM; // Calcule la coordonnée horizontale de texture entre 0 et 1.
    float v = static_cast<float>(i) / NP; // Calcule la coordonnée verticale de texture entre 0 et 1.

    glTexCoord2f(u, v); // Associe les coordonnées de texture au prochain sommet.
    glNormal3f(p.x, p.y, p.z); // Définit la normale : sur une sphère unité, elle égale la position.
    glVertex3f(p.x, p.y, p.z); // Envoie le sommet à OpenGL pour construire un triangle.
}

// FONCTION dessinerSphere : Construit les triangles de la sphère à partir des sommets calculés.
void dessinerSphere()
{
    glBegin(GL_TRIANGLES); // Commence le dessin de triangles indépendants.

    for (int i = 0; i < NP; i++) // Parcourt chaque bande entre deux latitudes.
    {
        for (int j = 0; j < NM; j++) // Parcourt chaque portion entre deux méridiens.
        {
            if (i > 0) // Évite un triangle dégénéré au premier pôle.
            {
                envoyerSommet(i, j); // Premier sommet du triangle supérieur.
                envoyerSommet(i + 1, j); // Deuxième sommet du triangle supérieur.
                envoyerSommet(i, j + 1); // Troisième sommet du triangle supérieur.
            }

            if (i < NP - 1) // Évite un triangle dégénéré au second pôle.
            {
                envoyerSommet(i, j + 1); // Premier sommet du second triangle.
                envoyerSommet(i + 1, j); // Deuxième sommet du second triangle.
                envoyerSommet(i + 1, j + 1); // Troisième sommet du triangle inférieur.
            }
        }
    }

    glEnd(); // Termine l’envoi des sommets de la primitive en cours.
}

// Dessine une sphère déformée et positionnée dans la scène.
// FONCTION ovale : Place, tourne et étire la sphère pour fabriquer une partie du dinosaure.
void ovale(float x, float y, float z,
           float rx, float ry, float rz,
           float angle)
{
    glPushMatrix();           // 1. Sauvegarder

    glTranslatef(x, y, z);    // 2. Déplacer
    glRotatef(angle, 0, 0, 1);// 3. Tourner
    glScalef(rx, ry, rz);     // 4. Déformer

    dessinerSphere();         // 5. Dessiner

    glPopMatrix();            // 6. Restaurer
}

// FONCTION dessinerSol : Dessine un sol vert uniforme.
void dessinerSol()
{
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_LIGHTING);
    glColor3f(0.0f, 1.0f, 0.0f);
    glBegin(GL_QUADS);
    glNormal3f(0, 1, 0);
    glVertex3f(-6, -1.26f, 6);
    glVertex3f(6, -1.26f, 6);
    glVertex3f(6, -1.26f, -6);
    glVertex3f(-6, -1.26f, -6);
    glEnd();
    glEnable(GL_LIGHTING);
}

// Assemble et dessine les différentes parties du dinosaure.
// FONCTION dessinerDinosaure : Assemble le corps, les pattes, la queue, le cou, la tête, la mâchoire et les yeux.
void dessinerDinosaure()
{
    glDisable(GL_TEXTURE_2D); // Désactive le texturage pour les objets suivants.
    glColor3f(0.12f, 0.30f, 0.12f); // Définit le vert foncé du dinosaure.

    ovale(0, 0, 0, 1.30f, 0.62f, 0.55f, 0); // Dessine corps principal a partir de la sphere deformee.

    ovale(-0.76f, -0.67f, -0.32f, 0.19f, 0.59f, 0.18f, 0); // Dessine une des quatre pattes a partir de la sphere deformee.
    ovale( 0.72f, -0.67f, -0.32f, 0.19f, 0.59f, 0.18f, 0); // Dessine une des quatre pattes a partir de la sphere deformee.
    ovale(-0.84f, -0.67f,  0.32f, 0.19f, 0.59f, 0.18f, 0); // Dessine une des quatre pattes a partir de la sphere deformee.
    ovale( 0.62f, -0.67f,  0.32f, 0.19f, 0.59f, 0.18f, 0); // Dessine une des quatre pattes a partir de la sphere deformee.

    glPushMatrix(); // Sauvegarde les transformations pour ne pas déplacer les autres objets.
    glTranslatef(-1.02f, 0.04f, 0); // Place le pivot de rotation de la queue.
    glRotatef(angleQueue, 0, 1, 0); // Fait osciller la queue autour de l’axe vertical Y.
    ovale(-0.70f, 0.08f, 0, 0.91f, 0.17f, 0.17f, -7); // Dessine queue allongee a partir de la sphere deformee.
    glPopMatrix(); // Restaure les transformations précédentes.

    ovale(1.19f, 0.65f, 0, 0.92f, 0.23f, 0.23f, 59); // Dessine cou incline a partir de la sphere deformee.

    ovale(1.78f, 1.43f, 0, 0.41f, 0.19f, 0.24f, 0); // Dessine tete a partir de la sphere deformee.

    glPushMatrix(); // Sauvegarde les transformations pour ne pas déplacer les autres objets.
    glTranslatef(1.59f, 1.32f, 0); // Place le pivot d’ouverture de la mâchoire.
    glRotatef(-angleMachoire, 0, 0, 1); // Fait pivoter la mâchoire autour de Z.
    ovale(0.26f, -0.03f, 0, 0.30f, 0.09f, 0.19f, 0); // Dessine machoire inferieure a partir de la sphere deformee.
    glPopMatrix(); // Restaure les transformations précédentes.

    glColor3f(0.03f, 0.03f, 0.03f); // Choisit une couleur presque noire pour les yeux.
    ovale(1.88f, 1.49f,  0.21f, 0.045f, 0.045f, 0.04f, 0); // Dessine un oeil noir a partir de la sphere deformee.
    ovale(1.88f, 1.49f, -0.21f, 0.045f, 0.045f, 0.04f, 0); // Dessine un oeil noir a partir de la sphere deformee.
}
// Dessine une petite sphère jaune représentant le soleil.
// FONCTION dessinerSoleil : Affiche une petite sphère jaune indépendante de l’éclairage.
void dessinerSoleil()
{
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT); // Sauvegarde les activations OpenGL et la couleur courante.

    glDisable(GL_LIGHTING); // Le soleil garde sa couleur jaune sans subir l’éclairage de la scène.
    glDisable(GL_TEXTURE_2D); // Désactive le texturage pour les objets suivants.
    glColor3f(1.0f, 0.85f, 0.10f); // Choisit le jaune du soleil.

    ovale(-3.0f, 3.0f, -2.0f, // Dessine le soleil sous forme de petite sphere.
           0.35f, 0.35f, 0.35f, 0.0f);

    glPopAttrib(); // Restaure l’éclairage, les textures et la couleur précédents.
}

// Configure les deux sources de lumière de la scène.
// FONCTION placerLumieres : Définit une lumière directionnelle et une lumière ponctuelle.
void placerLumieres()
{

    const GLfloat direction[] = {-3, 5, 4, 0}; // Direction de la lumière 0 : w=0 signifie lumière directionnelle.
    const GLfloat soleil[] = {0.78f, 0.75f, 0.66f, 1}; // Couleur diffuse chaude de la lumière directionnelle.
    glLightfv(GL_LIGHT0, GL_POSITION, direction); // Définit la direction de la première lumière.
    glLightfv(GL_LIGHT0, GL_DIFFUSE, soleil); // Définit sa couleur diffuse.

    const GLfloat position[] = {3, 2, -2, 1}; // Position de la lumière 1 : w=1 signifie lumière ponctuelle.
    const GLfloat lampe[] = {0.48f, 0.53f, 0.66f, 1}; // Couleur diffuse légèrement bleutée de la seconde lumière.
    glLightfv(GL_LIGHT1, GL_POSITION, position); // Place la seconde lumière dans la scène.
    glLightfv(GL_LIGHT1, GL_DIFFUSE, lampe); // Définit sa couleur diffuse.
    glLightf(GL_LIGHT1, GL_LINEAR_ATTENUATION, 0.12f); // Atténue l’intensité de la lumière ponctuelle avec la distance.
}

// Positionne la caméra et affiche toute la scène.
// FONCTION affichage : Configure la caméra et dessine toute la scène à chaque image.
void affichage()
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); // Efface l’ancienne image et le tampon de profondeur.
    glMatrixMode(GL_MODELVIEW); // Sélectionne la matrice des transformations et de la caméra.
    glLoadIdentity(); // Remet la matrice courante à l’identité.

    float a = radians(azimut); // Convertit l’angle horizontal en radians.
    float e = radians(elevation); // Convertit l’angle vertical en radians.
    float x = distanceCamera * std::cos(e) * std::sin(a); // Calcule la position X de la caméra en coordonnées sphériques.
    float y = distanceCamera * std::sin(e); // Calcule la hauteur de la caméra.
    float z = distanceCamera * std::cos(e) * std::cos(a); // Calcule la position Z de la caméra.

    gluLookAt(x, y, z, // Place l’œil de la caméra au point calculé.
              0, 0, 0, // Fait regarder la caméra vers l’origine de la scène.
              0, 1, 0); // Définit Y comme direction verticale de référence.

    placerLumieres(); // Actualise les positions des lumières dans la scène.
    dessinerSol(); // Dessine le sol avant le dinosaure.
    dessinerSoleil (); // Dessine la sphère jaune qui représente le soleil.
    glPolygonMode(GL_FRONT_AND_BACK, modeFilDeFer ? GL_LINE : GL_FILL); // Affiche le dinosaure en lignes si F est activé, sinon en faces pleines.
    dessinerDinosaure(); // Dessine le modèle du dinosaure.
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL); // Revient au rendu plein pour les dessins suivants.
    glutSwapBuffers(); // Affiche l’image préparée grâce au double tampon.
}

// Adapte la projection à la taille de la fenêtre.
// FONCTION redimensionner : Réajuste la projection quand la fenêtre change de taille.
void redimensionner(int largeur, int hauteur)
{
    if (largeur < 1) largeur = 1; // Évite une largeur nulle lors du redimensionnement.
    if (hauteur < 1) hauteur = 1; // Évite une division par zéro pour le rapport largeur/hauteur.

    glViewport(0, 0, largeur, hauteur); // Adapte la zone de dessin aux dimensions de la fenêtre.
    glMatrixMode(GL_PROJECTION); // Sélectionne la matrice de projection.
    glLoadIdentity(); // Remet la matrice courante à l’identité.
    gluPerspective(45.0, static_cast<double>(largeur) / hauteur, 0.1, 60.0); // Fixe un champ de vision de 45°, le ratio et les plans proche/lointain.
    glMatrixMode(GL_MODELVIEW); // Sélectionne la matrice des transformations et de la caméra.
}

// FONCTION clavier : Réagit aux touches z/Z, m/M, f/F et Échap.
void clavier(unsigned char touche, int, int)
{
    switch (touche) // Choisit l’action selon la touche pressée.
    {
        case 'z': // Touche z : rapprocher la caméra.
            distanceCamera -= 0.3f; // Réduit la distance de la caméra de 0,3 unité.
            if (distanceCamera < 3) distanceCamera = 3; // Empêche de trop rapprocher la caméra.
            break; // Sort du switch pour ne pas executer les autres cas.

        case 'Z': // Touche Z : éloigner la caméra.
            distanceCamera += 0.3f; // Augmente la distance de la caméra de 0,3 unité.
            if (distanceCamera > 20) distanceCamera = 20; // Limite l’éloignement à 20 unités.
            break; // Sort du switch pour ne pas executer les autres cas.

        case 'm': // Touche m minuscule : commande de la bouche.
        case 'M': // Touche M majuscule : même commande.
            ouvrirBouche = !ouvrirBouche; // Inverse l’état ouvert/fermé demandé pour la bouche.
            break; // Sort du switch pour ne pas executer les autres cas.

        case 'f': // Touche f minuscule : mode fil de fer.
        case 'F': // Touche F majuscule : même commande.
            modeFilDeFer = !modeFilDeFer; // Bascule entre triangles pleins et contours.
            break; // Sort du switch pour ne pas executer les autres cas.

        case 27: // Code ASCII de la touche Échap.
            std::exit(0); // Ferme le programme.
    }

    glutPostRedisplay(); // Demande à GLUT de redessiner la scène après un changement.
}

// FONCTION touchesSpeciales : Fait tourner la caméra avec les touches fléchées.
void touchesSpeciales(int touche, int, int)
{
    switch (touche) // Choisit l’action selon la touche pressée.
    {
        case GLUT_KEY_RIGHT: azimut += 5;    break; // Flèche droite : rotation horizontale de +5°.
        case GLUT_KEY_LEFT:  azimut -= 5;    break; // Flèche gauche : rotation horizontale de -5°.
        case GLUT_KEY_UP:    elevation += 5; break; // Flèche haut : augmente la hauteur angulaire de 5°.
        case GLUT_KEY_DOWN:  elevation -= 5; break; // Flèche bas : diminue la hauteur angulaire de 5°.
    }

    if (elevation > 85) elevation = 85; // Empêche la caméra de dépasser +85°.
    if (elevation < -85) elevation = -85; // Empêche la caméra de descendre sous -85°.
    glutPostRedisplay(); // Demande à GLUT de redessiner la scène après un changement.
}

// FONCTION mettreAJour : Met à jour les angles de la queue et de la mâchoire en fonction du temps.
void mettreAJour(int)
{
    int maintenant = glutGet(GLUT_ELAPSED_TIME); // Lit le temps écoulé en millisecondes depuis le lancement.
    float dt = (maintenant - tempsPrecedent) / 1000.0f; // Calcule le temps entre deux mises à jour, en secondes.
    tempsPrecedent = maintenant; // Mémorise le temps actuel pour la prochaine mise à jour.

    float secondes = maintenant / 1000.0f; // Convertit le temps total en secondes.
    angleQueue = 18.0f * std::sin(2.5f * secondes); // Anime automatiquement la queue entre environ -18° et +18°.

    float pas = 65.0f * dt; // Calcule le déplacement angulaire de la mâchoire à 65°/s.

    if (ouvrirBouche) // Teste si la commande actuelle est d’ouvrir la bouche.
    {
        angleMachoire += pas; // Augmente progressivement l’ouverture.
        if (angleMachoire > 30) angleMachoire = 30; // Bloque l’ouverture maximale à 30°.
    }
    else // Sinon : cas inverse de la condition precedente.
    {
        angleMachoire -= pas; // Referme progressivement la bouche.
        if (angleMachoire < 0) angleMachoire = 0; // Empêche la mâchoire de descendre sous 0°.
    }

    glutPostRedisplay(); // Demande à GLUT de redessiner la scène après un changement.
    glutTimerFunc(16, mettreAJour, 0); // Reprogramme une mise à jour après environ 16 ms.
}

// FONCTION main : Initialise OpenGL/GLUT, charge les ressources et lance la boucle principale.
int main(int argc, char** argv)
{
    glutInit(&argc, argv); // Initialise GLUT avec les arguments du programme.
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH); // Active double tampon, couleurs RGB et tampon de profondeur.
    glutInitWindowSize(900, 650); // Fixe la fenêtre initiale à 900 × 650 pixels.
    glutCreateWindow("PRimage2 - Diplodocus"); // Crée la fenêtre avec son titre.

    glClearColor(0.78f, 0.88f, 0.95f, 1); // Définit un fond bleu ciel clair.
    glEnable(GL_DEPTH_TEST); // Active le masquage des surfaces cachées par la profondeur.
    glEnable(GL_LIGHTING); // Active le calcul de lumière sur les surfaces.
    glEnable(GL_LIGHT0); // Active la lumière directionnelle.
    glEnable(GL_LIGHT1); // Active la lumière ponctuelle.
    glEnable(GL_NORMALIZE); // Normalise les normales après les déformations de sphère.
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE); // Lie la couleur courante aux composantes ambiante et diffuse du matériau.
    glEnable(GL_COLOR_MATERIAL); // Active la coloration du matériau via glColor3f.

    creerSphere(); // Prépare une seule fois la grille de points de la sphère.

    glutDisplayFunc(affichage); // Indique la fonction appelée pour redessiner la scène.
    glutReshapeFunc(redimensionner); // Indique la fonction appelée lors d’un redimensionnement.
    glutKeyboardFunc(clavier); // Indique la fonction qui traite les touches classiques.
    glutSpecialFunc(touchesSpeciales); // Indique la fonction qui traite les flèches.

    tempsPrecedent = glutGet(GLUT_ELAPSED_TIME); // Initialise l’horloge de l’animation.
    glutTimerFunc(16, mettreAJour, 0); // Reprogramme une mise à jour après environ 16 ms.
    glutMainLoop(); // Lance la boucle d’événements GLUT jusqu’à la fermeture.
    return 0; // Signale une fin normale si la boucle principale se termine.
}
