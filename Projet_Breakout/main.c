//COTTEL Thibault - 4A-AVM
//Projet BrickGame - S8

#define STB_EASY_FONT_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION

#include "stb_image.h"
#include "stb_easy_font.h"
#include <GLFW/glfw3.h>
#include <GL/gl.h>
#include <stdio.h>
#include <time.h>
#include <stdlib.h>
#include <math.h>




const int false = 0;
const int true = 1;
const int sizeWin_x = 500;
const int sizeWin_y = 500;
double clickX = 0.0;     //Coordonnee en X du clic
double clickY = 0.0;     //Coordonnee en Y du clic
int premierClic = false;         //False = pas clic, True = clic
int balleAAtteintLeHaut = 0; // 0 signifie  la balle n'a pas encore atteint le haut, 1 signifie que oui
int gameStarted = 0; // 0 : jeu pas commencé, 1 : jeu commencé
int score = 0;
int nbVies = 3;
float screenWidth;
float screenHeight;
int currentWidth = sizeWin_x;
int currentHeight = sizeWin_y;
GLuint VaisseauTextureID = 0;
GLuint backgroundTextureID0 = 0;
GLuint backgroundTextureID1 = 0;
GLuint backgroundTextureID2 = 0;
GLuint backgroundTextureID3 = 0;

// Convertit une coordonnée X pixel en coordonnée OpenGL (-1 à 1)
float toOpenGLX(float xPixel, int currentWindowWidth) { // J'ai renommé le paramètre pour clarifier son rôle ici
    if (currentWindowWidth == 0) return 0.0f; // Eviter division par zéro
    return (xPixel / (float)currentWindowWidth) * 2.0f - 1.0f;
}

// Convertit une coordonnée Y pixel en coordonnée OpenGL (-1 à 1)
float toOpenGLY(float yPixel, int currentWindowHeight) { // J'ai renommé le paramètre pour clarifier
    if (currentWindowHeight == 0) return 0.0f; // Eviter division par zéro
    return 1.0f - (yPixel / (float)currentWindowHeight) * 2.0f;
}


// Ajout d'un état pour gérer l'écran de démarrage et le game over
typedef enum {
    GAME_START,
    GAME_RUNNING,
    GAME_OVER
} GameState;

GameState gameState = GAME_START;

typedef struct {          //Définition de la structure "raquette"
    float x;
    float y;
    float width;
    float height;
} Raquette;

typedef struct {          //Définition de la structure "Balle"
    float rayon;
    float x;             //position en x
    float y;             //position en y
    float speedX;         //vitesse en x
    float speedY;         //vitesse en y
} Balle;

typedef enum {
    BONUS_NONE,
    BONUS_LIFE,
    BONUS_EXTRA_BALL
} BonusType;

typedef struct {
    float x;
    float y;
    float width;
    float height;
    int active;
    int resistance;
    BonusType bonus;
    int indestructible;
} Brique;

Raquette raquette;
Balle balle;
Brique briques[112];
int ExtraBall = false;
Balle extraBall;
int lastBrickHit = -1; // Déclaration pour la balle principale
int lastBrickHitExtraBall = -1; // Déclaration pour la deuxième balle (bonus)


void drawTexturedQuad(float x, float y, float width, float height, GLuint textureID) {
    if (textureID == 0) return;

    glEnable(GL_TEXTURE_2D);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);

    glBindTexture(GL_TEXTURE_2D, textureID); // Lie la texture AVANT de commencer à dessiner le quad

    glBegin(GL_QUADS);
        glTexCoord2f(0.0f, 0.0f); glVertex2f(x, y);
        glTexCoord2f(1.0f, 0.0f); glVertex2f(x + width, y);
        glTexCoord2f(1.0f, 1.0f); glVertex2f(x + width, y + height);
        glTexCoord2f(0.0f, 1.0f); glVertex2f(x, y + height);
    glEnd();

    glDisable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, 0); // Unbind après avoir dessiné
}

GLuint loadTexture(const char* filename) {
    GLuint textureID = 0; // Initialiser à 0 pour pouvoir vérifier si glGenTextures a fonctionné
    glGenTextures(1, &textureID);
    printf("loadTexture: Tentative de chargement de '%s'. ID généré: %u\n", filename, textureID);

    GLenum err = glGetError();
    if (err != GL_NO_ERROR || textureID == 0) { // Vérifier si glGenTextures a réussi
        fprintf(stderr, "loadTexture: Erreur OpenGL APRES glGenTextures OU textureID est 0 pour '%s': %u (0x%x)\n", filename, err, err);
        if (textureID != 0) glDeleteTextures(1, &textureID); // Nettoyer si un ID a été généré malgré l'erreur
        return 0; // Important de retourner 0 en cas d'échec ici
    }

    glBindTexture(GL_TEXTURE_2D, textureID);
    err = glGetError();
    if (err != GL_NO_ERROR) {
        fprintf(stderr, "loadTexture: Erreur OpenGL APRES glBindTexture pour '%s': %u (0x%x)\n", filename, err, err);
        glDeleteTextures(1, &textureID);
        return 0;
    }

    // --- Définir les paramètres de la texture ---
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    err = glGetError();
    if (err != GL_NO_ERROR) {
        fprintf(stderr, "loadTexture: Erreur OpenGL APRES glTexParameteri pour '%s': %u (0x%x)\n", filename, err, err);
        glDeleteTextures(1, &textureID);
        return 0;
    }

    // --- Charger l'image avec stb_image ---
    int width, height, nrChannels;
    stbi_set_flip_vertically_on_load(1);
    unsigned char *data = stbi_load(filename, &width, &height, &nrChannels, 0);

    if (data) {
        printf("loadTexture: '%s' chargee par stb_image. Dimensions: %dx%d, Canaux: %d\n", filename, width, height, nrChannels);

        GLenum format = GL_RGB;
        if (nrChannels == 4) {
            format = GL_RGBA;
        } else if (nrChannels == 3) {
            format = GL_RGB;
        } else {
             printf("loadTexture: '%s': Format non supporte (canaux=%d)\n", filename, nrChannels);
             stbi_image_free(data);
             glDeleteTextures(1, &textureID);
             return 0;
        }

        // Vérifier les erreurs AVANT glTexImage2D
        err = glGetError();
        if (err != GL_NO_ERROR) {
            fprintf(stderr, "loadTexture: Erreur OpenGL AVANT glTexImage2D pour '%s': %u (0x%x)\n", filename, err, err);
        }

        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);

        // Vérifier les erreurs APRES glTexImage2D - C'EST SOUVENT ICI LE PROBLEME
        err = glGetError();
        if (err != GL_NO_ERROR) {
            fprintf(stderr, "loadTexture: Erreur OpenGL APRES glTexImage2D pour '%s': %u (0x%x)\n", filename, err, err);
            fprintf(stderr, "   Details: format=0x%x, width=%d, height=%d\n", format, width, height);
            stbi_image_free(data);
            glDeleteTextures(1, &textureID);
            return 0; // Échec critique
        } else {
             printf("loadTexture: '%s' envoyee au GPU avec glTexImage2D avec succes.\n", filename);
        }
        stbi_image_free(data);
    } else {
        fprintf(stderr, "Erreur: Impossible de charger la texture '%s' avec stb_image. Raison: %s\n", filename, stbi_failure_reason());
        // stbi_failure_reason() peut donner plus d'informations si stbi_load échoue.
        glDeleteTextures(1, &textureID); // Important de supprimer l'ID si le chargement échoue
        return 0;
    }

    glBindTexture(GL_TEXTURE_2D, 0);
    printf("loadTexture: '%s' chargee et configuree avec succes. ID final: %u\n", filename, textureID);
    return textureID;
}

void initGame() {
    //Initialisation de la balle (position, rayon, vitesse)
    score = 0;
    balle.x = 0.0f;
    balle.y = raquette.y + raquette.height + balle.rayon * 1.1f;
    balle.rayon = 0.025f;
    balle.speedX = 0.0015f;
    balle.speedY = 0.0015f;
    balleAAtteintLeHaut = 0;
    gameStarted = 0;
    lastBrickHit = -1;
    lastBrickHitExtraBall = -1;
    ExtraBall = 0;
    nbVies = 3; // Réinitialiser le nombre de vies au début d'une partie

    // Initialisation des briques avec la disposition spécifique
    int nbLignes = 8;
    int nbColonnes = 14;
    float totalBrickWidth = 2.0f;
    float brickWidth = totalBrickWidth / nbColonnes;
    float brickHeight = 0.05f;
    float startX = -1.0f;
    float startY = 0.6f;
    int nbBonusBricks = 5;
    int bonusBricksAjoutees = 0;

    for (int lig = 0; lig < nbLignes; lig++) {
        for (int col = 0; col < nbColonnes; col++) {
            int brickIndex = lig * nbColonnes + col;
            briques[brickIndex].x = startX + (col * brickWidth);
            briques[brickIndex].y = startY - (lig * brickHeight);
            briques[brickIndex].width = brickWidth * 0.85f;
            briques[brickIndex].height = brickHeight;
            briques[brickIndex].active = 1;
            briques[brickIndex].resistance = 1; // Initialisation par défaut
            briques[brickIndex].bonus = BONUS_NONE;
            briques[brickIndex].indestructible = 0; // Par défaut, pas incassable

            // Rendre quelques briques spécifiques incassables en fonction de leur index
            if (brickIndex == 1 || brickIndex == 2 || brickIndex == 0
                || brickIndex == 12 || brickIndex == 13|| brickIndex == 11
                || brickIndex == 107 || brickIndex == 102|| brickIndex == 101|| brickIndex == 108)
                    {
                briques[brickIndex].resistance = 0;
                briques[brickIndex].indestructible = 1;
            }
            // Définition des couleurs et des résistances pour les briques cassables
            else {
                int ligne = lig;
                if (ligne == 0 || ligne == 1 || ligne == 2 || ligne == 3) {
                    briques[brickIndex].resistance = 3; // Cassable en 3 coups (orange)
                } else if (ligne == 4 || ligne == 5) {
                    briques[brickIndex].resistance = 2; // Cassable en 2 coups (vert)
                } else if (ligne == 6 || ligne == 7) {
                    briques[brickIndex].resistance = 1; // Cassable en 1 coup (jaune)
                }

                // Ajouter aléatoirement des briques bonus (seulement pour les briques cassables)
                if (briques[brickIndex].resistance > 0 && briques[brickIndex].resistance < 3 && bonusBricksAjoutees < nbBonusBricks && rand() % 50 == 0) {
                    int randomBonusType = rand() % 2;
                    if (randomBonusType == 0) {
                        briques[brickIndex].bonus = BONUS_LIFE;
                    } else if (randomBonusType == 1) {
                        briques[brickIndex].bonus = BONUS_EXTRA_BALL;
                    }
                    bonusBricksAjoutees++;
                }
            }
        }
    }

    raquette.x = 0.0f;
    raquette.y = -0.9f;
    raquette.width = 2 * brickWidth * 0.85f; // Ajuster la largeur de la raquette si nécessaire
    raquette.height = 0.02f;
}

void mouse_button_callback(GLFWwindow* window, int button, int action, int mods){
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
    {
        double xpos, ypos;
        glfwGetCursorPos(window, &xpos, &ypos); // Récupère les coordonnées du curseur en pixels

        // Convertit les coordonnées pixel du curseur en coordonnées OpenGL normalisées (-1 à 1)
        // en utilisant la largeur et la hauteur ACTUELLES de la fenêtre.
        double x_opengl = toOpenGLX((float)xpos, currentWidth);
        double y_opengl = toOpenGLY((float)ypos, currentHeight);

        // Stocke les coordonnées OpenGL du clic si nécessaire pour d'autres logiques
        clickX = x_opengl;
        clickY = y_opengl;

        if (gameState == GAME_START) { // Si on est sur l'écran de démarrage
            // Logique pour vérifier si le clic est sur un "bouton" de démarrage.
            // Les coordonnées x_opengl et y_opengl sont déjà dans l'espace -1 à 1.
            // Votre zone de bouton est définie par : x > -0.2 && x < 0.2 && y < 0.2 && y > -0.2
            // Il faut utiliser x_opengl et y_opengl pour cette comparaison.
            if (x_opengl > -0.2 && x_opengl < 0.2 && y_opengl < 0.2 && y_opengl > -0.2) {
                gameState = GAME_RUNNING; // Démarre le jeu
                premierClic = true;       // Utile si vous avez une logique de premier clic
                gameStarted = 1;          // Indique que le jeu est en cours
                // Il est bon de lancer la balle ici ou de préparer son lancement
                if (!balle.speedY && !balle.speedX) { // Si la balle n'a pas de vitesse (ex: après une perte de vie)
                    balle.speedX = (rand() % 2 == 0 ? 1 : -1) * 0.0015f;
                    balle.speedY = 0.0015f;
                    lastBrickHit = -1;
                }
            }
        } else if (gameState == GAME_RUNNING) { // Si on est sur l'écran de jeu
            // Logique pour le clic pendant le jeu (si nécessaire)
            // Par exemple, si gameStarted est à 0 (balle sur la raquette après une perte de vie),
            // ce clic pourrait lancer la balle.
            if (gameStarted == 0) { // Si la balle est en attente sur la raquette
                gameStarted = 1;
                // Donner une vitesse initiale à la balle si elle n'en a pas
                if (balle.speedY == 0 && balle.speedX == 0) { // Double check, normalement déjà 0 après une perte de vie
                    balle.speedX = (rand() % 2 == 0 ? 1 : -1) * 0.0015f;
                    balle.speedY = 0.0015f; // Lancer vers le haut
                    lastBrickHit = -1;
                }
            }
            premierClic = true; // Si cette variable a encore une utilité
        } else if (gameState == GAME_OVER) { // Si on est sur l'écran de game over
            // Un clic sur l'écran de game over réinitialise et redémarre le jeu.
            // Vous pouvez ajouter une condition pour vérifier si le clic est sur un bouton "Rejouer" spécifique
            // si vous en avez un, en utilisant x_opengl et y_opengl.
            // Pour l'instant, tout clic redémarre.
            initGame(); // Réinitialise les variables du jeu (score, vies, briques, etc.)
            gameState = GAME_RUNNING; // Change l'état du jeu
            balleAAtteintLeHaut = 0;
            // gameStarted sera 0 après initGame(), donc la balle sera sur la raquette.
            // Le joueur devra cliquer ou appuyer sur Espace/Entrée pour la lancer (géré dans update).
            // Ou vous pouvez mettre gameStarted = 1 directement si le clic doit lancer la balle immédiatement.
            // Pour la cohérence avec Espace/Entrée, laissons gameStarted à 0 pour l'instant.
            // L'update s'en chargera ou un autre clic/touche.
            // Si vous voulez que CE clic lance la balle :
            // gameStarted = 1;
            // balle.speedX = (rand() % 2 == 0 ? 1 : -1) * 0.0015f;
            // balle.speedY = 0.0015f;
            // lastBrickHit = -1;
        }
    }
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    currentWidth = width;
    currentHeight = height;
    screenWidth = (float)width;   // Pour drawText et toOpenGLX/Y
    screenHeight = (float)height; // Pour drawText et toOpenGLX/Y

    float targetAspectRatio = (float)sizeWin_x / (float)sizeWin_y; // Votre ratio de conception (1.0 ici)
    float windowAspectRatio = (float)width / (float)height;

    int vp_x, vp_y, vp_width, vp_height;

    if (windowAspectRatio > targetAspectRatio) {
        // Fenêtre plus large que la cible (pillarbox)
        vp_height = height;
        vp_width = (int)(height * targetAspectRatio);
        vp_x = (width - vp_width) / 2;
        vp_y = 0;
    } else {
        // Fenêtre plus haute ou égale à la cible (letterbox)
        vp_width = width;
        vp_height = (int)(width / targetAspectRatio);
        vp_x = 0;
        vp_y = (height - vp_height) / 2;
    }

    glViewport(vp_x, vp_y, vp_width, vp_height);
}

void drawText(const char *text, float x_pixel, float y_pixel, float r, float g, float b, int window_width, int window_height, float scale) {
    char buffer[99999]; // Assez grand
    int num_quads;

    // Coordonnées de départ du texte en espace normalisé
    float start_x_norm = toOpenGLX(x_pixel, window_width);
    float start_y_norm = toOpenGLY(y_pixel, window_height);

    // IMPORTANT: stb_easy_font_print doit être appelé avec (0,0) si on utilise glTranslatef et glScalef pour positionner le texte.
    // Les quads seront générés autour de l'origine locale (0,0).
    num_quads = stb_easy_font_print(0, 0, (char*)text, NULL, buffer, sizeof(buffer));

    glColor3f(r, g, b);
    glEnableClientState(GL_VERTEX_ARRAY);
    // Les données dans 'buffer' sont relatives à l'origine (0,0) passée à stb_easy_font_print.
    glVertexPointer(2, GL_FLOAT, 16, buffer);

    glPushMatrix();
        //Coin supérieur gauche du texte
        glTranslatef(start_x_norm, start_y_norm, 0.0f);
        glScalef(scale, -scale, 1.0f); // -scale pour Y car stb_easy_font dessine avec Y vers le bas

        glDrawArrays(GL_QUADS, 0, num_quads * 4);
    glPopMatrix();

    glDisableClientState(GL_VERTEX_ARRAY);
}

void drawCenteredText(const char *text, float y_pixel, float r, float g, float b, int window_width, int window_height, float scale_param) {
    if (text == NULL || *text == '\0') {
        return;
    }
    int text_width_stb_units = stb_easy_font_width((char*)text);
    if (text_width_stb_units == 0) return; // Pas de largeur, pas de texte à dessiner

    float text_pixel_width = (float)text_width_stb_units * scale_param * ((float)window_width / 2.0f);

    float centered_x_pixel = ((float)window_width / 2.0f) - (text_pixel_width / 2.0f);

    drawText(text, centered_x_pixel, y_pixel, r, g, b, window_width, window_height, scale_param);
}

int toutesLesBriquesDetruites() {
    int totalBricks = 8 * 14;
    for (int i = 0; i < totalBricks; i++) {
        if (briques[i].active) {
            return 0; // Au moins une brique est active
        }
    }
    return 1;
}

void update(GLFWwindow* window, double deltaTime) {
    static int wasGameStarted = 0; // Variable statique pour se souvenir de l'état précédent
    const int totalBricks = 8 * 14;

    if (gameState == GAME_START) {
        balle.x = raquette.x + raquette.width / 2.0f;
        balle.y = raquette.y + raquette.height + balle.rayon * 1.1f;
        if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_ENTER) == GLFW_PRESS) {
            gameState = GAME_RUNNING;
            premierClic = true;
            gameStarted = 1;
        } else {
            gameStarted = 0;
        }
    } else if (gameState == GAME_RUNNING) {
        /*
        if (gameStarted == 1 && wasGameStarted == 0) {
            for (int i = 0; i < totalBricks; i++) {
                briques[i].active = 0; // Ceci désactive toutes les briques au lancement, est-ce voulu?
            }
        }
        */
        if (toutesLesBriquesDetruites()) {
            initGame(); // Réinitialise le niveau mais garde score/vies
            balleAAtteintLeHaut = 0;
            gameStarted = 1; // Ou 0 si on veut attendre un clic pour relancer
            // Le score et le nombre de vies sont conservés comme avant
        }

        double mouseX, mouseY;
        glfwGetCursorPos(window, &mouseX, &mouseY);
        float normalizedMouseX = toOpenGLX((float)mouseX, currentWidth);
        raquette.x = normalizedMouseX - raquette.width / 2.0f;

        if (raquette.x < -1.0f) raquette.x = -1.0f;
        if (raquette.x + raquette.width > 1.0f) raquette.x = 1.0f - raquette.width;

        if (gameStarted == 1) { // Mouvement de la balle principale si le jeu est lancé
            balle.x += balle.speedX * deltaTime * 500;
            balle.y += balle.speedY * deltaTime * 500;
            // Rebond murs balle principale
            if (balle.x + balle.rayon > 1.0f) { balle.x = 1.0f - balle.rayon; balle.speedX = -fabs(balle.speedX); }
            else if (balle.x - balle.rayon < -1.0f) { balle.x = -1.0f + balle.rayon; balle.speedX = fabs(balle.speedX); }
            // Rebond haut de l'écran (plafond)
            if (balle.y + balle.rayon > 1.0f) { balle.y = 1.0f - balle.rayon; balle.speedY = -fabs(balle.speedY); }
            // Rebond sur la barre grise et réduction de la raquette
            if (balle.y + balle.rayon > 0.7f && balle.speedY > 0) { // Ajout de balle.speedY > 0 pour éviter multi-collisions
                balle.y = 0.7f - balle.rayon;
                balle.speedY = -fabs(balle.speedY); // S'assurer qu'elle rebondit vers le bas
                if (balleAAtteintLeHaut == 0) {
                    raquette.width /= 2.0f;
                    balleAAtteintLeHaut = 1;
                }
            }

            // Rebond raquette balle principale
            if (balle.y - balle.rayon < raquette.y + raquette.height &&
                balle.y + balle.rayon > raquette.y &&
                balle.x + balle.rayon > raquette.x &&
                balle.x - balle.rayon < raquette.x + raquette.width &&
                balle.speedY < 0) {

                balle.y = raquette.y + raquette.height + balle.rayon;
                float raquetteCenter = raquette.x + raquette.width / 2;
                float deltaX = balle.x - raquetteCenter;
                balle.speedX += deltaX * 0.008f;
                if (balle.speedX > 0.004f) balle.speedX = 0.004f;
                if (balle.speedX < -0.004f) balle.speedX = -0.004f;
                balle.speedY = fabs(balle.speedY);
                lastBrickHit = -1; // Réinitialiser si la balle touche la raquette
            }
            // Collision briques balle principale
            for (int i = 0; i < totalBricks; i++) {
                if (briques[i].active &&
                    balle.x + balle.rayon > briques[i].x &&
                    balle.x - balle.rayon < briques[i].x + briques[i].width &&
                    balle.y + balle.rayon > briques[i].y &&
                    balle.y - balle.rayon < briques[i].y + briques[i].height) {
                    if (lastBrickHit != i) {
                        float ballCenterX = balle.x;
                        float ballCenterY = balle.y;
                        float brickCenterX = briques[i].x + briques[i].width / 2.0f;
                        float brickCenterY = briques[i].y + briques[i].height / 2.0f;

                        float deltaX = ballCenterX - brickCenterX;
                        float deltaY = ballCenterY - brickCenterY;

                        float combinedHalfWidths = balle.rayon + briques[i].width / 2.0f;
                        float combinedHalfHeights = balle.rayon + briques[i].height / 2.0f;

                        float overlapX = combinedHalfWidths - fabs(deltaX);
                        float overlapY = combinedHalfHeights - fabs(deltaY);

                        int collidedHorizontally = 0;
                        int collidedVertically = 0;

                        if (overlapX >= 0 && overlapY >= 0) {
                            if (overlapX < overlapY) { // Collision horizontale plus probable
                                if (balle.speedX * deltaX <= 0) { // Balle va vers le centre de la brique sur X
                                    balle.speedX *= -1;
                                    collidedHorizontally = 1;
                                }
                                // Correction de position
                                if (deltaX > 0) balle.x = briques[i].x + briques[i].width + balle.rayon;
                                else balle.x = briques[i].x - balle.rayon;
                            } else { // Collision verticale plus probable ou égale
                                if (balle.speedY * deltaY <= 0) { // Balle va vers le centre de la brique sur Y
                                     balle.speedY *= -1;
                                     collidedVertically = 1;
                                }
                                // Correction de position
                                if (deltaY > 0) balle.y = briques[i].y + briques[i].height + balle.rayon;
                                else balle.y = briques[i].y - balle.rayon;
                            }
                        }

                        if (briques[i].indestructible == 0) {
                            briques[i].resistance--;
                            if (briques[i].resistance <= 0) {
                                briques[i].active = 0;
                                if (i / 14 < 2) score += 50;
                                else if (i / 14 < 4) score += 30;
                                else if (i / 14 < 6) score += 20;
                                else score += 10;

                                if (briques[i].bonus == BONUS_LIFE && nbVies < 3) {
                                    nbVies++;
                                    printf("Bonus Vie récupéré ! Vies : %d\n", nbVies);
                                } else if (briques[i].bonus == BONUS_EXTRA_BALL && !ExtraBall) {
                                    ExtraBall = true;
                                    extraBall.rayon = balle.rayon;
                                    extraBall.x = raquette.x + raquette.width / 2.0f;
                                    extraBall.y = raquette.y + raquette.height + extraBall.rayon * 1.1f;
                                    extraBall.speedX = (rand() % 2 == 0 ? 1 : -1) * 0.0015f; // Vitesse initiale aléatoire X
                                    extraBall.speedY = 0.0015f; // Toujours vers le haut
                                    lastBrickHitExtraBall = -1; // Important pour la nouvelle balle
                                    printf("Bonus Balle supplémentaire récupérée !\n");
                                }
                            }
                        }
                        lastBrickHit = i;
                        break; // Sortir de la boucle après une collision
                    }
                } else if (lastBrickHit == i) {
                    lastBrickHit = -1; // Réinitialiser si la balle n'est plus en contact
                }
            }
        } else { // Si gameStarted == 0 (balle collée à la raquette avant lancement)
            balle.x = raquette.x + raquette.width / 2.0f;
            balle.y = raquette.y + raquette.height + balle.rayon * 1.1f;
            if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_ENTER) == GLFW_PRESS) {
                gameStarted = 1;
                balle.speedX = (rand() % 2 == 0 ? 1 : -1) * 0.0015f; // Vitesse X initiale aléatoire
                balle.speedY = 0.0015f; // Toujours vers le haut
                lastBrickHit = -1; // Important pour la nouvelle balle
            }
        }
        wasGameStarted = gameStarted;

        // Gestion de la deuxième balle (ExtraBall)
        if (ExtraBall) {
            extraBall.x += extraBall.speedX * deltaTime * 500;
            extraBall.y += extraBall.speedY * deltaTime * 500;

            // Rebond murs extraBall
            if (extraBall.x + extraBall.rayon > 1.0f) { extraBall.x = 1.0f - extraBall.rayon; extraBall.speedX = -fabs(extraBall.speedX); }
            else if (extraBall.x - extraBall.rayon < -1.0f) { extraBall.x = -1.0f + extraBall.rayon; extraBall.speedX = fabs(extraBall.speedX); }

            // Rebond haut de l'écran extraBall
            if (extraBall.y + extraBall.rayon > 1.0f) { extraBall.y = 1.0f - extraBall.rayon; extraBall.speedY = -fabs(extraBall.speedY); }

            // Rebond barre grise extraBall
            if (extraBall.y + extraBall.rayon > 0.7f && extraBall.speedY > 0) {
                extraBall.y = 0.7f - extraBall.rayon;
                extraBall.speedY = -fabs(extraBall.speedY);
            }

            // Rebond raquette extraBall
            if (extraBall.y - extraBall.rayon < raquette.y + raquette.height &&
                extraBall.y + extraBall.rayon > raquette.y && /*extraBall.y > raquette.y + raquette.height / 2.0f &&*/
                extraBall.x + extraBall.rayon > raquette.x &&
                extraBall.x - extraBall.rayon < raquette.x + raquette.width &&
                extraBall.speedY < 0) {

                extraBall.y = raquette.y + raquette.height + extraBall.rayon;
                float raquetteCenter = raquette.x + raquette.width / 2;
                float deltaX_eb = extraBall.x - raquetteCenter;
                extraBall.speedX += deltaX_eb * 0.008f;
                if (extraBall.speedX > 0.004f) extraBall.speedX = 0.004f;
                if (extraBall.speedX < -0.004f) extraBall.speedX = -0.004f;
                extraBall.speedY = fabs(extraBall.speedY);
                lastBrickHitExtraBall = -1;
            }

            // Collision briques extraBall
            for (int i = 0; i < totalBricks; i++) {
                if (briques[i].active &&
                    extraBall.x + extraBall.rayon > briques[i].x &&
                    extraBall.x - extraBall.rayon < briques[i].x + briques[i].width &&
                    extraBall.y + extraBall.rayon > briques[i].y &&
                    extraBall.y - extraBall.rayon < briques[i].y + briques[i].height) {
                    if (lastBrickHitExtraBall != i) {
                        float ballCenterX_eb = extraBall.x;
                        float ballCenterY_eb = extraBall.y;
                        float brickCenterX_eb = briques[i].x + briques[i].width / 2.0f;
                        float brickCenterY_eb = briques[i].y + briques[i].height / 2.0f;

                        float deltaX_eb_brick = ballCenterX_eb - brickCenterX_eb;
                        float deltaY_eb_brick = ballCenterY_eb - brickCenterY_eb;

                        float combinedHalfWidths_eb = extraBall.rayon + briques[i].width / 2.0f;
                        float combinedHalfHeights_eb = extraBall.rayon + briques[i].height / 2.0f;

                        float overlapX_eb = combinedHalfWidths_eb - fabs(deltaX_eb_brick);
                        float overlapY_eb = combinedHalfHeights_eb - fabs(deltaY_eb_brick);

                        int collidedHorizontally_eb = 0;
                        int collidedVertically_eb = 0;

                        if (overlapX_eb >= 0 && overlapY_eb >= 0) {
                            if (overlapX_eb < overlapY_eb) {
                                if (extraBall.speedX * deltaX_eb_brick <= 0) {
                                    extraBall.speedX *= -1;
                                    collidedHorizontally_eb = 1;
                                }
                                if (deltaX_eb_brick > 0) extraBall.x = briques[i].x + briques[i].width + extraBall.rayon;
                                else extraBall.x = briques[i].x - extraBall.rayon;
                            } else {
                                if (extraBall.speedY * deltaY_eb_brick <= 0) {
                                     extraBall.speedY *= -1;
                                     collidedVertically_eb = 1;
                                }
                                if (deltaY_eb_brick > 0) extraBall.y = briques[i].y + briques[i].height + extraBall.rayon;
                                else extraBall.y = briques[i].y - extraBall.rayon;
                            }
                        }

                        if (briques[i].indestructible == 0) {
                            briques[i].resistance--;
                            if (briques[i].resistance <= 0) {
                                briques[i].active = 0;
                                if (i / 14 < 2) score += 50;
                                else if (i / 14 < 4) score += 30;
                                else if (i / 14 < 6) score += 20;
                                else score += 10;
                                // Bonus de vie pour la deuxième balle (si pas déjà 3 vies)
                                if (briques[i].bonus == BONUS_LIFE && nbVies < 3) {
                                    nbVies++;
                                    printf("Bonus Vie récupérée par la deuxième balle ! Vies : %d\n", nbVies);
                                }
                                // Pas de bonus de balle supplémentaire avec la deuxième balle (pour éviter 3+ balles)
                            }
                        }
                        lastBrickHitExtraBall = i;
                        break;
                    }
                } else if (lastBrickHitExtraBall == i) {
                    lastBrickHitExtraBall = -1;
                }
            }
            // Perte extraBall
            if (extraBall.y - extraBall.rayon < -1.0f) {
                ExtraBall = false;
                printf("Balle supplémentaire perdue.\n");
            }
        } // Fin if (ExtraBall)

        // Perte balle principale
        if (balle.y - balle.rayon < -1.0f) {
            nbVies--;
            gameStarted = 0; // Balle revient sur la raquette
            premierClic = false;
            if (ExtraBall) { // Si la balle principale est perdue, la deuxième l'est aussi
                ExtraBall = false;
                printf("Balle principale perdue, balle supplémentaire désactivée.\n");
            }
            if (nbVies <= 0) {
                gameState = GAME_OVER;
            } else {
                balle.speedX = 0; // Arrêter le mouvement horizontal
                balle.speedY = 0; // Arrêter le mouvement vertical (sera relancée au clic/touche)
            }
        }
    } else if (gameState == GAME_OVER) {
        if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_ENTER) == GLFW_PRESS) {
            initGame(); // Réinitialise tout pour une nouvelle partie
            gameState = GAME_RUNNING; // Retour au jeu
        }
    }
}

void displayStartScreen() {
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f); // Fond noir
    glClear(GL_COLOR_BUFFER_BIT);

    // Dessine l'image de fond (espace) sur tout l'écran.
    if (backgroundTextureID2 != 0) {
        drawTexturedQuad(-1.0f, -1.0f, 2.0f, 2.0f, backgroundTextureID2);
    } else {
        printf("Avertissement: backgroundTextureID2 est 0 dans displayStartScreen.\n"); // Corrigé ID
    }

    // --- Début du dessin du titre centré ---
    if (backgroundTextureID0 != 0) { // S'assurer que la texture du titre est chargée

        // Paramètres souhaités pour le titre
        const float desiredTitleWidthFraction = 0.85f;
        const float titleImageAspectRatio = 1.0f;

        // Calcul des dimensions normalisées
        float titleQuadWidth = 2.0f * desiredTitleWidthFraction;
        float titleQuadHeight = titleQuadWidth / titleImageAspectRatio;

        float titleQuadX = -titleQuadWidth / 2.0f; // Centre X (0.0) - Moitié de la largeur
        float titleCenterY = 0.35f;
        float titleQuadY = titleCenterY - titleQuadHeight / 2.0f; // Centre Y - Moitié de la hauteur

        // Dessine le titre avec les coordonnées et dimensions calculées
        drawTexturedQuad(titleQuadX, titleQuadY, titleQuadWidth, titleQuadHeight, backgroundTextureID0);

    } else {
        printf("Avertissement: backgroundTextureID0 (Titre) est 0 dans displayStartScreen.\n");
    }
    // --- Fin du dessin du titre centré ---

    // Vérifier les erreurs OpenGL APRES avoir dessiné le titre
    GLenum error = glGetError();
    if (error != GL_NO_ERROR) {
        fprintf(stderr, "Erreur OpenGL dans displayStartScreen apres drawTexturedQuad du titre: %u (0x%x)\n", error, error);
    }

    float instructionScale = 0.012f;
    float instructionY_pixel = currentHeight * 0.55f; // Plus bas sur l'écran (pixels depuis le haut)
    drawCenteredText("ESPACE pour commencer", instructionY_pixel, 1.0f, 0.1f, 0.1f, currentWidth, currentHeight, instructionScale); // Rouge
}

void displayGameOver() {
    //Dessin de l'image de fond
    if (backgroundTextureID3 != 0) {
        drawTexturedQuad(-1.0f, -1.0f, 2.0f, 2.0f, backgroundTextureID3);
    } else {
        printf("Avertissement: backgroundTextureID3 est 0 dans displayGameOver.\n");
    }

    GLenum error = glGetError();
    if (error != GL_NO_ERROR) {
        fprintf(stderr, "Erreur OpenGL dans displayGameOver apres drawTexturedQuad: %u (0x%x)\n", error, error);
    }

    //Dessin du rectangle semitransparent
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0.0f, 0.0f, 0.0f, 0.65f); // Noir avec 65% d'opacité

    //normalisation des valeurs du rectangle semitransparent
    float panelWidthNorm = 1.7f;
    float panelHeightNorm = 0.7f;
    float panelXNorm_start = -panelWidthNorm / 2.0f;
    float panelYNorm_start = -panelHeightNorm / 2.0f;

    glBegin(GL_QUADS);
        glVertex2f(panelXNorm_start, panelYNorm_start);                                 // Bas-Gauche
        glVertex2f(panelXNorm_start + panelWidthNorm, panelYNorm_start);                // Bas-Droit
        glVertex2f(panelXNorm_start + panelWidthNorm, panelYNorm_start + panelHeightNorm); // Haut-Droit
        glVertex2f(panelXNorm_start, panelYNorm_start + panelHeightNorm);               // Haut-Gauche
    glEnd();

    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);

    // --- Conversion des limites Y normalisées du panneau en Y pixels (depuis le haut de la fenêtre) ---
    float panelTopActualY_pixel = (1.0f - (panelYNorm_start + panelHeightNorm)) * (float)currentHeight / 2.0f;
    // --- Définition des échelles pour chaque texte ---
    float gameOverScale = 0.030f;
    float scoreScale    = 0.020f;
    float replayScale   = 0.006f;
    // --- Calcul des hauteurs approximatives des lignes de texte en pixels ---
    float gameOverLineHeightPixels = 8.0f * gameOverScale * ((float)currentHeight / 2.0f);
    float scoreLineHeightPixels    = 8.0f * scoreScale    * ((float)currentHeight / 2.0f);
    float replayLineHeightPixels   = 8.0f * replayScale   * ((float)currentHeight / 2.0f);
    // --- Espacement vertical entre les blocs de texte (en pixels) ---
    float verticalPaddingPixels = 20.0f;

    // "Game Over"
    float gameOverY_pixel = panelTopActualY_pixel + verticalPaddingPixels;

    // "Score Final"
    float scoreTextY_pixel = gameOverY_pixel + gameOverLineHeightPixels + verticalPaddingPixels;

    // "Instruction pour rejouer"
    float replayTextY_pixel = scoreTextY_pixel + scoreLineHeightPixels + verticalPaddingPixels;

    char finalScoreText[64];
    sprintf(finalScoreText, "Score final: %d", score);
    drawCenteredText("Game Over", gameOverY_pixel, 1.0f, 0.2f, 0.2f, currentWidth, currentHeight, gameOverScale); // Rouge
    drawCenteredText(finalScoreText, scoreTextY_pixel, 1.0f, 1.0f, 1.0f, currentWidth, currentHeight, scoreScale); // Blanc
    drawCenteredText("Appuyez sur Entree ou cliquez pour rejouer", replayTextY_pixel, 0.8f, 0.8f, 1.0f, currentWidth, currentHeight, replayScale); // Bleu clair/Cyan
}

void displayGame() {

    // Dessine l'image de fond texturée sur tout l'écran.
    if (backgroundTextureID1 != 0) { // S'assurer que la texture est chargée
        drawTexturedQuad(-1.0f, -1.0f, 2.0f, 2.0f, backgroundTextureID1);
    } else {
        printf("Avertissement: backgroundTextureID est 0 dans displayStartScreen.\n");
    }

    // Vérifier les erreurs OpenGL
    GLenum error = glGetError();
    if (error != GL_NO_ERROR) {
        fprintf(stderr, "Erreur OpenGL dans displayStartScreen apres drawTexturedQuad: %u (0x%x)\n", error, error);
    }

    //Trace la raquette
    glBegin(GL_QUADS);
    glColor3f(1.0, 1.0, 1.0);        //Blanc
    glVertex2f(raquette.x, raquette.y);
    glVertex2f(raquette.x + raquette.width, raquette.y);
    glVertex2f(raquette.x + raquette.width, raquette.y + raquette.height);
    glVertex2f(raquette.x, raquette.y + raquette.height);
    glEnd();

    //Dessine la balle principale (violet)
    glBegin(GL_TRIANGLE_FAN);
    glColor3f(1.0, 0.0, 1.0); // Violet
    glVertex2f(balle.x, balle.y);
    for (int i = 0; i <= 360; i++) {
        float angle = i * 3.14f / 180.0f;
        glVertex2f(balle.x + balle.rayon * cos(angle), balle.y + balle.rayon * sin(angle));
    }
    glEnd();

    // Dessine la deuxième balle (si elle est active)
    if (ExtraBall) {
        glBegin(GL_TRIANGLE_FAN);
        glColor3f(1.0f, 0.4f, 1.0f); // Violet      //COULEUR DEUXIEME BALLE
        glVertex2f(extraBall.x, extraBall.y);
        for (int i = 0; i <= 360; i++) {
            float angle = i * 3.14f / 180.0f;
            glVertex2f(extraBall.x + extraBall.rayon * cos(angle), extraBall.y + extraBall.rayon * sin(angle));
        }
        glEnd();
    }

    //Dessine les briques en fonction de leur résistance
    int totalBricks = 8 * 14; //Nombre total de briques
    for (int i = 0; i < totalBricks; i++) {
        if (briques[i].active) {
            glBegin(GL_QUADS);
            // Détermine la couleur en fonction de la résistance
            if (briques[i].resistance == 1) {
                glColor3f(1.0, 1.0, 0.0);          //jaune
            } else if (briques[i].resistance == 2) {
                glColor3f(0.0, 1.0, 0.0);          //vert
            } else if (briques[i].resistance == 3) {
                glColor3f(1.0, 0.5, 0.0);          //orange
            } else if (briques[i].resistance == 4) {
                glColor3f(1.0, 0.0, 0.0);          //rouge
            } else {
                // Couleur par défaut si la résistance n'est pas dans les cas ci-dessus (indestructible)
                glColor3f(0.3f, 0.3f, 1.0f);      //gris
            }
            glVertex2f(briques[i].x, briques[i].y);
            glVertex2f(briques[i].x + briques[i].width, briques[i].y);
            glVertex2f(briques[i].x + briques[i].width, briques[i].y + briques[i].height);
            glVertex2f(briques[i].x, briques[i].y + briques[i].height);
            glEnd();
        }
    }

    // Dessine les vies restantes en haut à droite
    float affichageVies = 0.06f;
    float startX = 0.7f; // Position de départ en X (côté droit)
    float startY = 0.9f; // Position en Y (haut)
    float spacing = 0.1f; // Espace entre les carrés de vie

    for (int i = 0; i < nbVies; i++) {
        glBegin(GL_QUADS);
        glColor3f(1.0f, 0.0f, 0.0f); // Rouge pour les vies
        glVertex2f(startX + i * spacing, startY);
        glVertex2f(startX + i * spacing + affichageVies, startY);
        glVertex2f(startX + i * spacing + affichageVies, startY - affichageVies);
        glVertex2f(startX + i * spacing, startY - affichageVies);
        glEnd();
    }

    // Ligne de démarcation
    glLineWidth(5.0f); //Epaisseur de la ligne
    glBegin(GL_LINES);
    glColor3f(0.5f, 0.5f, 0.5f); // Couleur de la ligne (gris)
    glVertex2f(-1.0f, 0.7f);      // Point de départ de la ligne (ajuste le Y selon la hauteur des briques)
    glVertex2f(1.0f, 0.7f);       // Point d'arrivée de la ligne
    glEnd();

    //Dessine texte (coin supérieur gauche)
    char scoreText[64];
    sprintf(scoreText, "Score: %d", score);
    drawText(scoreText, 10.0f, 30.0f, 1.0f, 1.0f, 1.0f, screenWidth, screenHeight, 0.02f);
}
void display(GLFWwindow* window) {
    // Configuration de la projection orthographique
    // Puisque le letterboxing/pillarboxing est géré par glViewport dans le callback,
    // la projection peut rester simple, définissant l'espace de coordonnées du jeu.
    // Le jeu est toujours dessiné dans un espace logique de -1 à 1 sur X et Y.
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-1.0, 1.0, -1.0, 1.0, -1.0, 1.0); // (gauche, droite, bas, haut, proche, loin)

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    if (gameState == GAME_START) {
        displayStartScreen();
    } else if (gameState == GAME_RUNNING) {
        displayGame();
    } else if (gameState == GAME_OVER) {
        displayGameOver();
    }
}

int main(void) {
    screenWidth = sizeWin_x;
    screenHeight = sizeWin_y;
    printf("screenWidth: %f, screenHeight: %f\n", screenWidth, screenHeight);

    // srand(time(NULL));

    if (!glfwInit()) { //
        fprintf(stderr, "Erreur lors de l'initialisation de GLFW\n");
        return -1;
    }

    srand(time(NULL));

    // Créer la fenêtre (et le contexte OpenGL associé)
    GLFWwindow* window = glfwCreateWindow(sizeWin_x, sizeWin_y, "Breakout", NULL, NULL);
    if (!window) {
        fprintf(stderr, "Erreur lors de la creation de la fenetre GLFW\n");
        glfwTerminate();
        return -1;
    }

    // Optionnel: rendre la fenêtre redimensionnable ou non
    // glfwSetWindowAttrib(window, GLFW_RESIZABLE, true); // Ou false si vous préférez

    // 2. Rendre le contexte OpenGL de la fenêtre courant << INDISPENSABLE AVANT TOUT APPEL GL
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    framebuffer_size_callback(window, sizeWin_x, sizeWin_y);

    // 3. Vérifier si le contexte est bien actif (bonne pratique)
    if (!glfwGetCurrentContext()) {
        fprintf(stderr, "Erreur: Aucun contexte OpenGL courant apres glfwMakeContextCurrent\n");
        glfwTerminate();
        return -1;
    }

    // --- C'EST SEULEMENT À PARTIR D'ICI QUE LES APPELS OPENGL SONT VALIDES ---

    // Activer le mélange pour la transparence
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Charger la texture pour le titre
    backgroundTextureID0 = loadTexture("titre.png");
    printf("main: backgroundTextureID (pour 'titre.png') charge avec ID: %u\n", backgroundTextureID0);
    if (backgroundTextureID0 == 0) {
        fprintf(stderr, "ERREUR CRITIQUE: Impossible de charger la texture 'titre.png'. Sortie.\n");
        glfwTerminate();
        return -1;
    }

    // Charger la texture pour l'image de fond in game(background)
    backgroundTextureID1 = loadTexture("background.png");
    printf("main: backgroundTextureID (pour 'background.png') charge avec ID: %u\n", backgroundTextureID1);
    if (backgroundTextureID1 == 0) {
        fprintf(stderr, "ERREUR CRITIQUE: Impossible de charger la texture 'background.png'. Sortie.\n");
        glfwTerminate();
        return -1;
    }

    // Charger la texture pour l'image de fond (background)
    backgroundTextureID2 = loadTexture("espace.png");
    printf("main: backgroundTextureID (pour 'espace.png') charge avec ID: %u\n", backgroundTextureID2);
    if (backgroundTextureID2 == 0) {
        fprintf(stderr, "ERREUR CRITIQUE: Impossible de charger la texture 'espace.png'. Sortie.\n");
        glfwTerminate();
        return -1;
    }

    // Charger la texture pour l'image de fond gamever(background)
    backgroundTextureID3 = loadTexture("jarjar.png");
    printf("main: backgroundTextureID (pour 'jarjar.png') charge avec ID: %u\n", backgroundTextureID2);
    if (backgroundTextureID3 == 0) {
        fprintf(stderr, "ERREUR CRITIQUE: Impossible de charger la texture 'espace.png'. Sortie.\n");
        glfwTerminate();
        return -1;
    }

    // Charger la texture pour le vaisseau
    VaisseauTextureID = loadTexture("test.png");
    printf("main: VaisseauTextureID (pour 'test.png') charge avec ID: %u\n", VaisseauTextureID);
    if (VaisseauTextureID == 0) {
        fprintf(stderr, "ERREUR CRITIQUE: Impossible de charger la texture 'test.png'.\n");
        // glfwTerminate();
        // return -1;
    }

    // --- FIN DES INITIALISATIONS OPENGL ET CHARGEMENT DE RESSOURCES ---


    glfwSetMouseButtonCallback(window, mouse_button_callback); //détecter le clic

    initGame(); // Initialiser les éléments du jeu

    double previousTime = glfwGetTime();
    while (!glfwWindowShouldClose(window)) {
        double currentTime = glfwGetTime();
        double deltaTime = currentTime - previousTime;
        previousTime = currentTime;

        update(window, deltaTime);
        display(window);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}
