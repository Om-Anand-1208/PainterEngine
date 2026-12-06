#pragma once
#include "scene/Scene.hpp"
#include <glm/gtc/matrix_inverse.hpp>
#include <algorithm>
#include <cmath>
#include <span>
#include <stdexcept>
#include <string>

// Bound float inverse calculations and relative conditioning. Reflections are
// allowed for programmatic draws; the importer retains its stricter policy.
inline void validateDrawItems(std::span<const DrawItem> items) {
    for (size_t i=0; i<items.size(); ++i) {
        validateArt(items[i].art);
        const auto& m=items[i].object.model;
        auto invalid=[&] { throw std::invalid_argument("Invalid model transform for draw " + std::to_string(i) + " mesh " + std::to_string(items[i].mesh)); };
        for (int c=0;c<4;++c) for(int r=0;r<4;++r)
            if (!std::isfinite(m[c][r])) invalid();
        if (m[0][3]!=0 || m[1][3]!=0 || m[2][3]!=0 || m[3][3]!=1) invalid();
        glm::dmat3 a(m);
        double norm=0;
        for(int c=0;c<3;++c) { double sum=0; for(int r=0;r<3;++r) sum+=std::abs(a[c][r]); norm=std::max(norm,sum); }
        if (norm<1e-6 || norm>1e6) invalid();
        const double determinant=glm::determinant(a);
        if (!std::isfinite(determinant) || determinant==0) invalid();
        const auto inverse=glm::inverse(a);
        double invnorm=0;
        for(int c=0;c<3;++c) { double sum=0; for(int r=0;r<3;++r) sum+=std::abs(inverse[c][r]); invnorm=std::max(invnorm,sum); }
        if (!std::isfinite(invnorm) || invnorm>1e6 || norm*invnorm>1e6) invalid();
    }
}
