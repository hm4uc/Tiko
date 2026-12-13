#pragma once
#include <algorithm>

namespace tiko {
// Shared geometry for Direct2D content, native controls and hit testing.
// All dimensions are device-independent pixels; scrolling only translates y.
struct EditorLayout {
    bool stacked = false;
    float top = 0, previewX = 0, previewY = 0, previewWidth = 0, previewHeight = 0;
    float faceHeight = 0, formX = 0, formBase = 0, formWidth = 0;
    float startY = 0, skipY = 0, duplicateY = 0, recoverY = 0, removeY = 0, extent = 0;
};
struct StudioLayout {
    float width, height, sidebar, margin, left, content;
    bool shortWindow, compactGallery, inspector;
    float titleTop, titleSize, pageTop, filtersTop, countTop, gridTop;
    float searchX, searchY, searchWidth, galleryWidth;
    int columns;
    float cardWidth, thumbnailHeight, cardHeight;

    StudioLayout(float w, float h) : width(w), height(h) {
        sidebar = w < 1000 ? 76.f : 194.f;
        margin = w < 900 ? 20.f : 30.f;
        left = sidebar + margin;
        content = std::max(1.f, w - left - margin);
        shortWindow = h < 620;
        compactGallery = w < 900 || shortWindow;
        inspector = w >= 1150 && h >= 700;
        titleTop = shortWindow ? 18.f : 52.f;
        titleSize = w < 900 ? 24.f : 31.f;
        pageTop = shortWindow ? 92.f : 165.f;
        filtersTop = compactGallery ? (shortWindow ? 111.f : 187.f) : 155.f;
        countTop = filtersTop + 44;
        gridTop = filtersTop + 86;
        searchWidth = compactGallery ? content : std::min(250.f, content * .35f);
        searchX = compactGallery ? left : left + content - searchWidth;
        searchY = compactGallery ? (shortWindow ? 66.f : 141.f) : 22.f;
        galleryWidth = content - (inspector ? 284.f : 0.f);
        const float minimumCardWidth = width < 900 ? 200.f : 220.f;
        columns = std::max(1, static_cast<int>((galleryWidth + 16) / (minimumCardWidth + 16)));
        cardWidth = (galleryWidth - 16 * (columns - 1)) / columns;
        thumbnailHeight = cardWidth * 220 / 360;
        if (shortWindow)
            thumbnailHeight = std::min(thumbnailHeight, 112.f);
        cardHeight = thumbnailHeight + 61;
    }
    bool footerAction(int page) const {
        return page == 1 || page == 2 || (page == 0 && !inspector);
    }
    float viewportTop(int page) const {
        return page == 0 ? gridTop - 3 : pageTop - 12;
    }
    float viewportBottom(int page) const {
        return height - (footerAction(page) ? 90.f : 30.f);
    }
    EditorLayout editor(int page, float scroll) const {
        EditorLayout e;
        e.stacked = content < 660;
        e.top = pageTop - scroll;
        e.previewX = left;
        e.previewY = e.top + 78;
        e.previewWidth = e.stacked ? content : std::clamp(content * .43f, 230.f, 380.f);
        e.previewHeight = e.stacked ? 270.f : 350.f;
        e.faceHeight = e.stacked ? 166.f : 224.f;
        e.formX = e.stacked ? left : left + e.previewWidth + 25;
        e.formWidth = e.stacked ? content : content - e.previewWidth - 25;
        e.startY = e.previewY + e.previewHeight + 18;
        e.skipY = e.startY + 56;
        e.formBase = e.stacked ? e.previewY + e.previewHeight + 24 - 75 : e.top;
        if (e.stacked && page == 2)
            e.formBase = e.skipY + 36 + 24 - 75;
        e.duplicateY = e.stacked ? e.formBase + 592 : e.top + 446;
        e.recoverY = e.duplicateY + 49;
        e.removeY = e.recoverY + 49;
        e.extent = (page == 1 ? std::max(e.formBase + 575, e.removeY + 38)
                              : std::max(e.formBase + 728, e.skipY + 36)) +
                   scroll + 35;
        return e;
    }
};
} // namespace tiko
