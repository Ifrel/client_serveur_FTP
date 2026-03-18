---
title: "TITRE DU TP"
subtitle: "Unité d'Enseignement - L3/M1 Informatique"
author: "VOTRE NOM ET PRÉNOM – Groupe X"
date: \today

documentclass: report
classoption:
  - 11pt
  - a4paper

# Font settings
mainfont: "DejaVu Serif" 
monofont: "DejaVu Sans Mono" 

geometry:
  - top=2cm
  - bottom=2cm
  - left=2cm
  - right=2cm

toc: true
toc-depth: 2
number-sections: true
colorlinks: true
highlight-style: tango

header-includes:
  # --- PACKAGES ---
  - \usepackage{xcolor}
  - \usepackage{tcolorbox}
  - \tcbuselibrary{skins, breakable}
  - \usepackage{fancyhdr}
  - \usepackage{setspace}
  - \usepackage{hyperref}
  - \usepackage{sectsty}
  - \usepackage{fvextra}

  # --- COLORS ---
  - \definecolor{mainblue}{HTML}{1F4FD8}
  - \definecolor{softgray}{HTML}{F5F6FA}
  - \definecolor{codebg}{HTML}{F0F0F0}
  - \definecolor{darkgray}{HTML}{2F3640}
  - \definecolor{alertred}{HTML}{C0392B}
  - \definecolor{successgreen}{HTML}{27AE60}
  - \definecolor{alertyellow}{HTML}{F1C40F}
  - \definecolor{bordergray}{HTML}{E1E1E1}

  # --- HYPERLINKS ---
  - \hypersetup{linkcolor=mainblue, urlcolor=mainblue, citecolor=mainblue}

  # --- PAGE HEADER/FOOTER ---
  - \pagestyle{fancy}
  - \fancyhf{}
  - \fancyhead[L]{\textbf{\textcolor{mainblue}{Compte-Rendu de TP}}}
  - \fancyhead[R]{\textcolor{darkgray}{L3 Informatique}}
  - \fancyfoot[C]{\thepage}
  - \renewcommand{\headrulewidth}{0.4pt}

  # --- TITLES (Sectsty) ---
  - \chapterfont{\color{mainblue}\huge\bfseries}
  - \sectionfont{\color{darkgray}\Large\bfseries}
  - \subsectionfont{\color{mainblue}\large\bfseries}

  # --- CODE BLOCK CONFIGURATION (Simplified) ---
  # We use a simple frame for Shaded to avoid complex interaction issues
  - \definecolor{shadecolor}{HTML}{F0F0F0}
  - \renewenvironment{Shaded}{\begin{snugshade}}{\end{snugshade}}
  
  # Ensure code wraps
  - \fvset{breaklines=true, breakanywhere=true}

  # --- RESPONSE/QUOTE BLOCK CONFIGURATION ---
  - \let\oldquote\quote
  - \let\endoldquote\endquote
  - \renewenvironment{quote}{\begin{tcolorbox}[breakable, colback=white, colframe=mainblue, leftrule=3pt, rightrule=0pt, toprule=0pt, bottomrule=0pt, arc=0pt, sharp corners=all, left=5mm, fontupper=\color{darkgray}, parbox=false]}{\end{tcolorbox}}
---

# Exercice 1

Votre réponse ici...

```c
// Exemple de code
int main() {
    return 0;
}
```

```
