// Section 5 : augmentation des donnees d'entrainement
// Places libres (0) ou occupees (1), LBP en gris + plus proche voisin (SAD).
// Usage : LBP.exe [dossier_des_images]     (par defaut : C:/CNRPark)

#include <opencv2/opencv.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include <vector>

const int N_TEST = 500;  // images de test par classe (les memes qu'aux sections 3 et 4)

typedef std::vector<float> Descripteur;

// ---------- Transformations geometriques ----------
cv::Mat miroir(const cv::Mat& image)
{
    cv::Mat resultat;
    cv::flip(image, resultat, 1);  // gauche <-> droite
    return resultat;
}

cv::Mat rotation(const cv::Mat& image, double degres)
{
    const cv::Point2f centre(image.cols / 2.f, image.rows / 2.f);
    cv::Mat resultat;
    cv::warpAffine(image, resultat, cv::getRotationMatrix2D(centre, degres, 1.0),
                   image.size(), cv::INTER_LINEAR, cv::BORDER_REFLECT);
    return resultat;
}

// ---------- Transformations des pixels ----------
cv::Mat luminosite(const cv::Mat& image, double contraste, double decalage)
{
    cv::Mat resultat;
    image.convertTo(resultat, -1, contraste, decalage);
    return resultat;
}

cv::Mat gamma(const cv::Mat& image, double g)
{
    cv::Mat table(1, 256, CV_8U), resultat;
    for (int i = 0; i < 256; ++i)
        table.at<uchar>(i) = cv::saturate_cast<uchar>(255.0 * std::pow(i / 255.0, g));
    cv::LUT(image, table, resultat);
    return resultat;
}

cv::Mat flou(const cv::Mat& image)
{
    cv::Mat resultat;
    cv::GaussianBlur(image, resultat, cv::Size(3, 3), 0);
    return resultat;
}

enum Augmentation { AUCUNE, GEOMETRIQUE, PIXELS, LES_DEUX, NB_AUGMENTATIONS };
const char* NOMS[NB_AUGMENTATIONS] = { "Aucune", "Geometrique", "Pixels", "Les deux" };

// L'image d'origine, suivie de ses variantes.
std::vector<cv::Mat> augmenter(const cv::Mat& image, Augmentation a)
{
    std::vector<cv::Mat> images = { image };
    if (a == GEOMETRIQUE || a == LES_DEUX)
    {
        images.push_back(miroir(image));
        images.push_back(rotation(image, 10));
        images.push_back(rotation(image, -10));
    }
    if (a == PIXELS || a == LES_DEUX)
    {
        images.push_back(luminosite(image, 1.2, 20));   // plus clair
        images.push_back(luminosite(image, 0.8, -20));  // plus sombre
        images.push_back(gamma(image, 1.5));
        images.push_back(flou(image));
    }
    return images;
}

// ---------- Descripteurs LBP (comme a la section 4) ----------
void ajouterLBP(const cv::Mat& gris, Descripteur& sortie)
{
    const int dl[8] = { -1, -1, -1,  0,  1,  1,  1,  0 };
    const int dc[8] = { -1,  0,  1,  1,  1,  0, -1, -1 };
    float h[256] = { 0 };

    for (int l = 1; l < gris.rows - 1; ++l)
        for (int c = 1; c < gris.cols - 1; ++c)
        {
            const uchar centre = gris.at<uchar>(l, c);
            int code = 0;
            for (int k = 0; k < 8; ++k)
                code = (code << 1) | (gris.at<uchar>(l + dl[k], c + dc[k]) > centre ? 1 : 0);
            h[code] += 1.f;
        }
    sortie.insert(sortie.end(), h, h + 256);
}

Descripteur decrire(const cv::Mat& gris, bool pyramide)
{
    Descripteur d;
    if (!pyramide)
    {
        ajouterLBP(gris, d);
        return d;
    }
    for (int niveau = 3; niveau >= 1; --niveau)
    {
        cv::Mat reduite;
        cv::resize(gris, reduite, cv::Size(gris.cols * niveau / 3, gris.rows * niveau / 3),
                   0, 0, cv::INTER_AREA);
        for (int i = 0; i < niveau; ++i)
            for (int j = 0; j < niveau; ++j)
                ajouterLBP(reduite(cv::Range(reduite.rows * i / niveau, reduite.rows * (i + 1) / niveau),
                                   cv::Range(reduite.cols * j / niveau, reduite.cols * (j + 1) / niveau)), d);
    }
    return d;
}

// ---------- Donnees ----------
std::vector<std::string> listerImages(const std::string& racine, const std::string& classe)
{
    std::vector<cv::String> tous;
    cv::glob(racine + "/*.jpg", tous, true);

    std::vector<std::string> images;
    for (const auto& f : tous)
    {
        std::string chemin = f;
        std::replace(chemin.begin(), chemin.end(), '\\', '/');
        if (chemin.find("/" + classe + "/") != std::string::npos)
            images.push_back(chemin);
    }
    std::sort(images.begin(), images.end());
    std::mt19937 generateur(42);
    std::shuffle(images.begin(), images.end(), generateur);
    return images;
}

bool charger(std::vector<cv::Mat>& jeu, const std::vector<std::string>& fichiers, int debut, int nombre)
{
    for (int i = debut; i < debut + nombre; ++i)
    {
        const cv::Mat gris = cv::imread(fichiers[i], cv::IMREAD_GRAYSCALE);
        if (gris.empty())
        {
            std::cerr << "Image illisible : " << fichiers[i] << '\n';
            return false;
        }
        jeu.push_back(gris);
    }
    return true;
}

int main(int argc, char** argv)
{
    const std::string racine = argc > 1 ? argv[1] : "C:/CNRPark";
    const std::vector<std::string> fichiers[2] = { listerImages(racine, "free"),
                                                   listerImages(racine, "busy") };
    std::vector<cv::Mat> training[2], test[2];
    for (int label = 0; label < 2; ++label)
    {
        if (fichiers[label].size() < 2 * N_TEST)
        {
            std::cerr << "Pas assez d'images dans " << racine << '\n';
            return 1;
        }
        if (!charger(training[label], fichiers[label], 0, N_TEST) ||
            !charger(test[label], fichiers[label], N_TEST, N_TEST))
            return 1;
    }

    std::ofstream csv("resultats_section5.csv");
    csv << "Echelle;Images_par_classe;Augmentation;Taille_training;Reconnaissance;Precision;Rappel;VN;FP;FN;VP\n";
    std::printf("Echelle Images Augmentation  Training    Taux    Precision  Rappel     VN   FP   FN   VP\n");

    const int tailles[] = { 25, 100, 500 };  // images d'origine par classe

    for (int pyramide = 0; pyramide < 2; ++pyramide)
    {
        std::vector<Descripteur> requetes[2];
        for (int label = 0; label < 2; ++label)
            for (const auto& image : test[label]) requetes[label].push_back(decrire(image, pyramide == 1));

        for (int n : tailles)
            for (int a = 0; a < NB_AUGMENTATIONS; ++a)
            {
                // Seul le training est augmente, jamais le test.
                std::vector<Descripteur> base;
                std::vector<int> labels;
                for (int label = 0; label < 2; ++label)
                    for (int i = 0; i < n; ++i)
                        for (const auto& variante : augmenter(training[label][i], static_cast<Augmentation>(a)))
                        {
                            base.push_back(decrire(variante, pyramide == 1));
                            labels.push_back(label);
                        }

                int confusion[2][2] = { { 0, 0 }, { 0, 0 } };
                for (int reel = 0; reel < 2; ++reel)
                    for (const auto& r : requetes[reel])
                    {
                        float meilleur = 0;
                        int predit = -1;
                        for (size_t e = 0; e < base.size(); ++e)
                        {
                            float sad = 0;
                            for (size_t i = 0; i < r.size(); ++i) sad += std::abs(r[i] - base[e][i]);
                            if (predit < 0 || sad < meilleur) { meilleur = sad; predit = labels[e]; }
                        }
                        ++confusion[reel][predit];
                    }

                const int vn = confusion[0][0], fp = confusion[0][1];
                const int fn = confusion[1][0], vp = confusion[1][1];
                const double taux = 100.0 * (vp + vn) / (2 * N_TEST);
                const double precision = vp + fp > 0 ? 100.0 * vp / (vp + fp) : 0;
                const double rappel = 100.0 * vp / N_TEST;
                const char* echelle = pyramide ? "multi" : "simple";
                const int total = static_cast<int>(base.size());

                std::printf("%-7s %6d %-13s %8d  %6.2f %%  %6.2f %%  %6.2f %%  %4d %4d %4d %4d\n",
                            echelle, n, NOMS[a], total, taux, precision, rappel, vn, fp, fn, vp);
                std::fflush(stdout);
                csv << echelle << ';' << n << ';' << NOMS[a] << ';' << total << ';' << taux << ';'
                    << precision << ';' << rappel << ';' << vn << ';' << fp << ';' << fn << ';' << vp << '\n';
            }
    }
    return 0;
}
