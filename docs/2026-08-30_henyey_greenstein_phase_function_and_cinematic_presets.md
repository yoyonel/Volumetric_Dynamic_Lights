# Fonction de Phase Henyey-Greenstein & Presets Cinématiques de Diffusion Volumétrique

**Date :** 30 Août 2026  
**Auteur :** Antigravity Agent & Pair Programmer  
**Statut :** 📘 *Documentation Technique & Guide Artistique de Rendu*  
**Domaine :** Rendu Volumétrique Temps Réel, Optique Atmosphérique, Shaders GLSL, Modélisation Mie / Rayleigh  

---

## 1. Fondements Physiques et Modélisation Mathématique

Dans un milieu participant (brouillard, poussière, fumée, eau trouble), lorsqu'un rayon de lumière rencontre une particule microscopique, il ne continue pas simplement sa trajectoire : il est **diffusé (scattering)** dans diverses directions angulaires.

La **fonction de phase** $P(\theta)$ décrit la distribution de probabilité angulaire de cette redirection lumineuse.

### Formule d'Henyey-Greenstein (1941) :
$$P(\theta, g) = \frac{1 - g^2}{4\pi \left(1 + g^2 - 2g\cos\theta\right)^{3/2}}$$

```
                      Rayon Incident (L)
                              │
                              ▼
                     [ Particule de Brume ]
                            / | \
                           /  |  \
                          /   |   \
                         ▼    ▼    ▼
                   Diffusion vers l'Avant (g > 0)
                          \       /
                           \     /
                            ▼   ▼
                        Oeil Caméra (V)
```

### Paramètres :
- $\theta$ : Angle de diffusion entre la direction incidente de la lumière $(\vec{L})$ et la direction du rayon de vue de la caméra $(\vec{V})$ :
  $$\cos\theta = \frac{\vec{L}}{\|\vec{L}\|} \cdot \frac{\vec{V}}{\|\vec{V}\|}$$
- $g \in [-0.90, +0.90]$ : **Facteur d'anisotropie de Henyey-Greenstein**. Il caractérise la forme et la taille des particules du milieu.

---

## 2. Comportement Visuel selon le Facteur d'Anisotropie ($g$)

```
┌────────────────────────────────────────────────────────────────────────────────────────┐
│                        COMPORTEMENT OPTIQUE DE LA FONCTION                             │
├────────────────────────────────────────────────────────────────────────────────────────┤
│ g = 0.00 ──► Diffusion Isotrope (Rayleigh) ──► Halo sphérique doux uniforme            │
│ g > 0.00 ──► Diffusion vers l'Avant (Mie)  ──► Faisceaux perçants & éblouissement     │
│ g < 0.00 ──► Rétro-diffusion (Backscatter) ──► Halo visible dos à la lumière           │
└────────────────────────────────────────────────────────────────────────────────────────┘
```

1. **Diffusion Isotrope ($g = 0.00$) — Régime de Rayleigh** :
   - Les particules sont plus petites que la longueur d'onde de la lumière (molécules d'air pur).
   - La lumière est redistribuée uniformément dans toutes les directions.
   - Le volume lumineux apparaît comme un **cocon doux et homogène**, indépendant de l'orientation de la caméra.

2. **Forte Diffusion vers l'Avant ($g \in [0.50, 0.90]$) — Régime de Mie** :
   - Les particules sont plus grandes ou comparables à la longueur d'onde (gouttelettes d'eau, aérosols, fumée dense).
   - **Regard face à la source** ($\cos\theta \to 1$) : La luminosité est amplifiée exponentiellement $\implies$ halo perçant, éblouissement réaliste ("forward glare").
   - **Regard de biais ou de dos** ($\cos\theta \le 0$) : Le milieu devient quasiment transparent et sombre $\implies$ mise en valeur des faisceaux découpés par les ombres.

3. **Rétro-Diffusion ($g < 0$) — Régime Réfléchissant** :
   - Particules rugueuses, opaques ou minérales (poussière lunaire, anneaux planétaires).
   - La lumière rebondit préférentiellement vers sa source.

---

## 3. Catalogue des Presets Cinématiques & Physiques (Jeux Vidéo & Réalisme)

Le tableau suivant liste les valeurs recommandées et intégrées dans l'application :

| Preset UI | Valeur $g$ | Référence Réelle / Jeu Vidéo | Signature Visuelle & Usage |
| :--- | :---: | :--- | :--- |
| **Isotropic** | `0.00` | Air pur, haute altitude, gaz raréfié | Halo sphérique uniforme, brume ambiante diffuse et reposante. |
| **Dust / Sand** | `0.35` | Poussière en suspension, tempête de sable, usine désaffectée | Faisceaux larges et épais sans aveuglement excessif. |
| **Morning Fog** | `0.55` | Brume matinale, forêt humide, smog londonien | Diffusion atmosphérique réaliste, faisceaux volumétriques doux. |
| **God Rays** | `0.70` | Rayons crépusculaires à travers vitraux / cathédrales / canopée | Colonnes de lumière bien délimitées et spectaculaires. |
| **Alan Wake Torch** | `0.80` | Lampe torche Survival Horror (*Alan Wake*, *Silent Hill*, *Resident Evil*) | Cône perçant très dense qui découpe l'obscurité face au joueur. |
| **Car Headlights** | `0.88` | Phares de voiture sous pluie battante, sous-marin abyssal | Cône ultra-directionnel aveuglant dans l'axe direct ("mur blanc"). |
| **Backscatter** | `-0.35` | Poussière minérale rétro-réfléchissante, nébuleuse spatiale | Éclairage en contre-jour inversé, réflexion diffuse vers la source. |

---

## 4. Implémentation dans les Shaders GLSL

Dans le shader volumétrique [`assets/shaders/VolumetricPointLight.fp`](../assets/shaders/VolumetricPointLight.fp) :

```glsl
// Fonction de phase physique Henyey-Greenstein
float henyeyGreensteinPhase(float cosTheta, float g)
{
    float g2 = g * g;
    float denom = 1.0 + g2 - 2.0 * g * cosTheta;
    return (1.0 - g2) / (4.0 * 3.14159265 * pow(max(denom, 0.0001), 1.5));
}

// Dans la boucle de raymarching :
float cosTheta = dot(lightDir / Ldist, viewVecNorm);
float phase = (abs(phaseAnisotropy) < 0.001) ? 1.0 : henyeyGreensteinPhase(cosTheta, phaseAnisotropy);

scatteredLightAmount += linearAttenuation * stepLenWorld * tScat * shadow * phase;
```

---

## 5. Extensions Avancées Future-Proof

1. **Dual-Lobe Henyey-Greenstein (Standard AAA)** :
   Pour éviter que le cône d'une lampe torche ne disparaisse complètement lorsqu'on le regarde de côté, les moteurs AAA mélangent deux lobes :
   $$P_{\text{Dual}}(\theta) = w \cdot P(\theta, g_1) + (1 - w) \cdot P(\theta, g_2)$$
   - $g_1 = +0.80$ (lobe principal vers l'avant à $85\%$).
   - $g_2 = -0.20$ (lobe secondaire rétro-diffusé à $15\%$).

2. **Diffusion Dépendante de la Longueur d'Onde (Rayleigh Chromatique)** :
   - Coefficients de diffusion variables selon la couleur : $\beta_{\text{blue}} > \beta_{\text{green}} > \beta_{\text{red}}$ ($\propto \frac{1}{\lambda^4}$) pour reproduire les ciels bleus et couchers de soleil dorés.
