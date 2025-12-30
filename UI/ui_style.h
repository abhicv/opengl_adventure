#ifndef UI_STYLE_H
#define UI_STYLE_H

MUI_Style buttonStyle = {
    .buttonStyle = {
        .idleColor = {150, 150, 150, 255},
        .highlightColor = {51, 153, 255, 255},
        .textColor = {51, 153, 255, 255},
        .fontSize = 20,
    },
};

MUI_Style sliderStyle = {
    .sliderStyle = {
        .bgColor = {51, 153, 255, 255},
        .sliderColor = {51, 153, 255, 255},
    }
};

MUI_Style textStyle = {
    .textStyle = {
        .textColor = {255, 255, 255, 255},
    }
};

#endif //UI_STYLE_H
