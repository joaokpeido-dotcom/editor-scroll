#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <algorithm>
#include <cmath>

using namespace geode::prelude;

class $modify(ScrollEditorUI, EditorUI) {
    // Zoom multiplicativo: cada passo muda a mesma porcentagem,
    // entao a velocidade parece igual de perto e de longe.
    void zoomPasso(int direcao, CCPoint foco) {
        auto layer = m_editorLayer->m_objectLayer;

        float passo = static_cast<float>(Mod::get()->getSettingValue<double>("zoom-step"));
        float maximo = static_cast<float>(Mod::get()->getSettingValue<double>("max-zoom"));

        float atual = layer->getScale();
        float fator = direcao > 0 ? 1.f + passo : 1.f / (1.f + passo);
        float novo = std::clamp(atual * fator, 0.1f, maximo);

        // ponto da fase que deve continuar parado na tela
        auto pontoNaFase = layer->convertToNodeSpace(foco);

        // deixa o jogo atualizar o que for dele (limitado a 4x)
        this->updateZoom(std::min(novo, 4.f));

        // aplica o zoom real, que pode passar de 4x
        layer->setScale(novo);
        auto novoNaTela = layer->convertToWorldSpace(pontoNaFase);
        layer->setPosition(layer->getPosition() + (foco - novoNaTela));

        m_editorZoom = novo;
        if (m_zoomLabel) {
            m_zoomLabel->setString(fmt::format("Zoom: {:.2f}x", novo).c_str());
        }

        this->updateGridNodeSize();
        this->moveGamelayer({0.f, 0.f});
    }

    $override
    bool scrollWheel(float y, float x) {
        // durante o playtest, mantem o comportamento original
        if (m_editorLayer->m_playbackMode == PlaybackMode::Playing) {
            return EditorUI::scrollWheel(y, x);
        }

        // alguns sistemas mandam o valor no eixo horizontal quando Shift esta apertado
        float delta = y != 0.f ? y : x;
        if (delta == 0.f) return true;
        float sinal = delta > 0.f ? 1.f : -1.f; // positivo = scroll para baixo

        auto teclado = CCKeyboardDispatcher::get();
        float velocidade = static_cast<float>(Mod::get()->getSettingValue<double>("pan-speed"));

        if (teclado->getControlKeyPressed()) {
            // Ctrl + scroll: zoom na posicao do mouse
            this->zoomPasso(sinal < 0.f ? 1 : -1, getMousePos());
        }
        else if (teclado->getShiftKeyPressed()) {
            // Shift + scroll: baixo vai para a direita, cima para a esquerda
            this->moveGamelayer({-sinal * velocidade, 0.f});
        }
        else if (y != 0.f) {
            // so scroll: cima e baixo
            this->moveGamelayer({0.f, sinal * velocidade});
        }
        else {
            // scroll horizontal de touchpad
            this->moveGamelayer({-sinal * velocidade, 0.f});
        }
        return true;
    }

    // botoes de zoom usam a mesma regra, a partir do centro da tela
    $override
    void zoomIn(CCObject*) {
        this->zoomPasso(1, CCDirector::get()->getWinSize() / 2);
    }

    $override
    void zoomOut(CCObject*) {
        this->zoomPasso(-1, CCDirector::get()->getWinSize() / 2);
    }
};
