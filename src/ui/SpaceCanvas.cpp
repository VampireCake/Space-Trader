#include "SpaceCanvas.h"

#include <gui/Color.h>
#include <gui/Context.h>
#include <gui/DrawableString.h>
#include <gui/Shape.h>
#include <gui/Transformation.h>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>

namespace space
{
// Putanja za snimanje igre nalazi se u folderu
std::string SpaceCanvas::savePath()
{
#ifdef _WIN32
    const char* home = std::getenv("USERPROFILE");
#else
    const char* home = std::getenv("HOME");
#endif

    std::filesystem::path directory = home ? std::filesystem::path(home) : std::filesystem::current_path();
    return (directory / ".spacetrader-canvas" / "voyage.txt").string();
}

// Konstruktor odredjuje vrste ulaznih dogadjaja koje Canvas prima
SpaceCanvas::SpaceCanvas() 
    : gui::Canvas({gui::InputDevice::Event::Keyboard, gui::InputDevice::Event::PrimaryClicks, gui::InputDevice::Event::SecondaryClicks, gui::InputDevice::Event::CursorMove, gui::InputDevice::Event::CursorDrag})
    , _controller(savePath())
    , _lastFrame(std::chrono::steady_clock::now())
{
    // Canvas prima tastaturu tek kada moze dobiti fokus
    initializeColors();
    enableResizeEvent(true);
    registerForFocusEvents();
    registerForScrollEvents();
    setFocusable(true);

    // Ogranicavamo crtanje na granice Canvasa i trazimo 60 slika u sekundi
    setClipsToBounds();
    setPreferredFrameRateRange(60.0f, 60.0f);
}

// Prvi prikaz inicijalizira velicinu i pokrece animaciju
void SpaceCanvas::onInitialAppearance()
{
    // Bazna klasa priprema Canvas prije prvog crtanja
    gui::Canvas::onInitialAppearance();


    gui::Size size;
    getSize(size);
    onResize(size);

    // Pocetno vrijeme i fokus postavljamo prije pokretanja animacije
    _lastFrame = std::chrono::steady_clock::now();
    setFocus();
    startAnimation();
}

// Zaustavljamo animaciju prije zatvaranja i brisemo komande igre
void SpaceCanvas::onClose()
{
    stopAnimation();
    _controller.clearInput();

    gui::Canvas::onClose();
}

// Pauziramo simulaciju i resetujemo mjerenje vremena
void SpaceCanvas::suspend()
{
    _controller.loseFocus();
    _lastFrame = std::chrono::steady_clock::now();
}


// Prelazak na drugi prozor automatski pauzira igru
void SpaceCanvas::onFocusOut()
{
    suspend();
}


void SpaceCanvas::onResize(const gui::Size& size)
{
    if (size.width <= 0.0 || size.height <= 0.0)
    {
        return;
    }

    // Mali prozor skalira cijeli interfejs
    // Crtanje i obrada misa koriste iste logicke koordinate
    _displayScale = std::min({1.0, size.width / MinCanvasWidth, size.height / MinCanvasHeight});
    _controller.resize(size.width / _displayScale, size.height / _displayScale);
}


// Fiksne boje pretvaramo u natID identifikatore samo jednom
void SpaceCanvas::initializeColors()
{
    for (auto rgb : colors::All)
    {
        td::Color value(static_cast<td::BYTE>((rgb >> 16) & 255), static_cast<td::BYTE>((rgb >> 8) & 255), static_cast<td::BYTE>(rgb & 255));
        _colors.emplace(rgb, gui::Color::toColorID(value));
    }
}
const gui::Font* SpaceCanvas::font(int size)
{
    auto found = _fonts.find(size);
    if (found != _fonts.end())
    {
        return found->second.get();
    }

    // Font se kreira samo prvi put za trazenu velicinu i ostaje ziv u mapi
    auto native = std::make_unique<gui::Font>();

    native->create("Arial", static_cast<float>(size), size >= 18 ? gui::Font::Style::Bold : gui::Font::Style::Normal, gui::Font::Unit::LogicalPixel);

    auto* result = native.get();
    _fonts.emplace(size, std::move(native));

    return result;
}


// Izvrsavanje jedne naredbe crtanja pomocu natID
void SpaceCanvas::paint(const DrawCommand& command)
{
    td::ColorID native = _colors.at(command._color);
    gui::Point point(command._position._x, command._position._y);

    // Svaka vrsta naredbe se prevodi u odgovarajucu natID operaciju crtanja
    switch (command._kind)
    {
    case Primitive::Rectangle:
    {
        // natID pravougaonik ocekuje koordinate dva suprotna ugla
        gui::Rect rectangle(command._position._x, command._position._y, command._position._x + command._extent._x, command._position._y + command._extent._y);
        gui::Shape::drawRect(rectangle, native);

        break;
    }

    case Primitive::Line:
        // Kod linije polje extent sadrzi drugu krajnju tacku
        gui::Shape::drawLine(point, gui::Point(command._extent._x, command._extent._y), native, static_cast<float>(command._width), td::LinePattern::Solid, 1.0f);
        break;

    case Primitive::Circle:
    {
        // Krug moze biti ispunjen bojom ili nacrtan samo kao kontura
        gui::Shape shape;
        shape.createCircle(gui::Circle(point, command._radius), static_cast<float>(command._width));
        if (command._filled)
        {
            shape.drawFill(native);
        }
        else
        {
            shape.drawWire(native);
        }

        break;
    }

    case Primitive::Polygon:
    {
        // Vrhove poligona pretvaramo iz vektora igre u natID tacke
        std::vector<gui::Point> points;
        points.reserve(command._points.size());
        for (const auto& vertex : command._points)
        {
            points.emplace_back(vertex._x, vertex._y);
        }

        gui::Shape shape;
        shape.createPolygon(points.data(), points.size());
        shape.drawFill(native);
        break;
    }

    case Primitive::Text://Din-editovano
        // Tekst se crta na zadanoj poziciji koristeci odgovarajuci font
    {
        const gui::Font* textFont = font(command._fontSize);
        gui::Point textPoint = point;

        if (command._centeredText)
        {
            gui::Size textSize;
            textFont->measureString(command._text.c_str(),
                command._text.size(), textSize);
            textPoint.x -= textSize.width / 2.0;
        }

        gui::DrawableString::draw(command._text.c_str(), command._text.size(),
            textPoint, textFont, native);
        break;
    }

    case Primitive::Arc://Din
    {
        gui::Shape shape;//Crtanje luka moze biti ispunjeno bojom ili nacrtano samo kao kontura
        shape.createArc(gui::Circle(point, command._radius), static_cast<float>(command._extent._x), static_cast<float>(command._extent._y), static_cast<td::BYTE>(command._width));
        if (command._filled)
        {
            shape.drawWire(native);
        }
        else
        {
            shape.drawWire(native);
        }
        break;
    }
    }
}


// Glavna funkcija iscrtavanja Canvasa
void SpaceCanvas::onDraw(const gui::Rect&)
{
    // sat mjeri proteklo vrijeme izmedju dva poziva
    auto now = std::chrono::steady_clock::now();
    double elapsed = std::chrono::duration<double>(now - _lastFrame).count();
    _lastFrame = now;
    _controller.tick(elapsed);

    // Kontekst cuva stanje crtanja dok transformacija skalira logicke koordinate
    gui::Context context;
    gui::Transformation transform;
    transform.scale(_displayScale);
    transform.appendToContext();

    // Scena daje naredbe redom od pozadine prema elementima interfejsa
    for (const auto& command : _controller.draw())
    {
        paint(command);
    }
}

// Prevodi natID dogadjaj tastature u znak koji razumije kontroler
char SpaceCanvas::translateKey(const gui::Key& key) const
{
    if (key.getCode() == 32)
    {
        return ' ';
    }

    if (key.getType() == gui::Key::Type::ASCII)
    {
        return key.getChar();
    }

    if (key.getType() == gui::Key::Type::Virtual)
    {
        switch (key.getVirtual())
        {
        case gui::Key::Virtual::Up:
            return 'w';
        case gui::Key::Virtual::Down:
            return 's';
        case gui::Key::Virtual::Left:
            return 'a';
        case gui::Key::Virtual::Right:
            return 'd';
        case gui::Key::Virtual::Esc:
            return 27;
        case gui::Key::Virtual::F1:
            return '?';
        case gui::Key::Virtual::F5:
            return 'k';
        case gui::Key::Virtual::F9:
            return 'l';
        default:
            break;
        }
    }

    return 0;
}

bool SpaceCanvas::onKeyPressed(const gui::Key& key)
{
    if (key.getType() == gui::Key::Type::Virtual)
    {
        switch (key.getVirtual())
        {
        case gui::Key::Virtual::PgUp:
            _controller.scrollLog(-3);
            return true;
        case gui::Key::Virtual::PgDown:
            _controller.scrollLog(3);
            return true;
        default:
            break;
        }
    }

    char character = translateKey(key);
    if (!character || key.isAltCtrlOrCmdPressed())
    {
        return false;
    }

    _controller.key(character, true);
    return true;
}

// Otpustanje tipke prekida kontinuiranu komandu
bool SpaceCanvas::onKeyReleased(const gui::Key& key)
{
    char character = translateKey(key);
    if (!character)
    {
        return false;
    }

    _controller.key(character, false);
    return true;
}

// Pretvaranje koordinata ulaznog dogadjaja
Vec2 SpaceCanvas::pointerPosition(const gui::InputDevice& device) const
{
    // Obrnuto skaliranje pretvara stvarnu poziciju misa u logicku poziciju Canvasa
    const auto& point = device.getFramePoint();
    return {point.x / _displayScale, point.y / _displayScale};
}


// Lijevi klik postavlja fokus i bira dugme ili objekat
void SpaceCanvas::onPrimaryButtonPressed(const gui::InputDevice& device)
{
    setFocus();
    _controller.beginMapDrag(pointerPosition(device));
}

void SpaceCanvas::onPrimaryButtonReleased(const gui::InputDevice& device)
{
    _controller.endMapDrag();
}

// Desni klik zadaje cilj navigacije
void SpaceCanvas::onSecondaryButtonPressed(const gui::InputDevice& device)
{
    setFocus();
    _controller.click(pointerPosition(device), true);
}

// Pomjeranje misa osvjezava stanje iznad dugmadi
void SpaceCanvas::onCursorMoved(const gui::InputDevice& device)
{
    _controller.pointer(pointerPosition(device));
}

void SpaceCanvas::onCursorDragged(const gui::InputDevice& device)
{
    _controller.updateMapDrag(pointerPosition(device));
}

bool SpaceCanvas::onScroll(const gui::InputDevice& device)
{
    const gui::Point& delta = device.getScrollDelta();
    if (std::abs(delta.y) < 0.001)
    {
        return false;
    }

    _controller.scrollLog(delta.y > 0.0 ? 1 : -1);
    return true;
}
}
