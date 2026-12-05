#pragma once

#include "game/system/GhostFile.hh"

#include <egg/math/Vector.hh>

namespace Kinoko::System {

/// @brief Converts a raw stick input into the range used by @ref RaceInputState
/// @param rawStick The raw stick input in the range `[0, 14]` to convert
/// @return The converted input in the range  `[-1.0f, 1.0f]`
[[nodiscard]] static constexpr f32 RawStickToState(u8 rawStick) {
    return (static_cast<f32>(rawStick) - 7.0f) / 7.0f;
}

/// @brief Generates an array of the 15 discrete stick values in the range `[-1.0f, 1.0f]`
/// @return An array of the 15 discrete stick values in the range `[-1.0f, 1.0f]`
[[nodiscard]] consteval std::array<f32, 15> StickStates() {
    std::array<f32, 15> states{};
    for (size_t i = 0; i < states.size(); ++i) {
        states[i] = RawStickToState(static_cast<u8>(i));
    }
    return states;
}

/// @brief Describes the type of controller being used
enum class ControlSource {
    Unknown = -1,  ///< No controller
    Core = 0,      ///< WiiMote
    Freestyle = 1, ///< WiiMote + Nunchuk
    Classic = 2,   ///< Classic Controller
    Gamecube = 3,  ///< GameCube Controller
    Ghost = 4,     ///< The inputs are driven by the ghost data
    AI = 5,        ///< CPU player controller
    Host = 6,      ///< Added in Kinoko, represents an external program
};

/// @brief Describes the type of trick input being pressed on the controller
enum class Trick {
    None = 0,  ///< No trick input
    Up = 1,    ///< An up trick
    Down = 2,  ///< A down trick
    Left = 3,  ///< A left side trick
    Right = 4, ///< A right side trick
};

/// @brief Represents the state of controller inputs
struct RaceInputState {
    u16 buttons;         ///< A bitfield of the buttons being pressed
    u16 buttonsRaw;      ///< Raw representation of button presses
    EGG::Vector2f stick; ///< The X and Y components of the analog stick `[-1.0f, 1.0f]`
    u8 stickXRaw;        ///< The integer X component of the analog stick `[0, 14]`
    u8 stickYRaw;        ///< The integer Y component of the analog stick `[0, 14]`
    Trick trick;         ///< The current @ref Trick being performed
    u8 trickRaw;         ///< Raw representation of the trick being performed

    RaceInputState();
    virtual ~RaceInputState();

    void reset();

    [[nodiscard]] bool isValid() const;

    /// @brief Checks if there are any invalid buttons
    /// @return `true` if no invalid buttons are present, `false` otherwise
    /// @details Validation with the previous input state doesn't happen because it doesn't exist.
    /// Therefore, we cannot check here if e.g. the drift button is pressed when it shouldn't be.
    [[nodiscard]] bool isButtonsValid() const {
        return !(buttons & ~0xf);
    }

    /// @brief Checks if the trick input is valid
    /// @return `true` if the trick input is valid, `false` otherwise
    [[nodiscard]] bool isTrickValid() const {
        switch (trick) {
        case Trick::None:
        case Trick::Up:
        case Trick::Down:
        case Trick::Left:
        case Trick::Right:
            return true;
        default:
            return false;
        }
    }

    /// @brief Checks if the acceleration button is being pressed
    /// @return `true` if the acceleration button is being pressed, `false` otherwise
    /// @details The accelerate button is the first button in the bitmask (0x01).
    [[nodiscard]] bool accelerate() const {
        return !!(buttons & 0x1);
    }

    /// @brief Checks if the brake button is being pressed
    /// @return `true` if the brake button is being pressed, `false` otherwise
    /// @details The brake button is the second button in the bitmask (0x02).
    [[nodiscard]] bool brake() const {
        return !!(buttons & 0x2);
    }

    /// @brief Checks if the item button is being pressed
    /// @return `true` if the item button is being pressed, `false` otherwise
    /// @details The item button is the third button in the bitmask (0x04).
    [[nodiscard]] bool item() const {
        return !!(buttons & 0x4);
    }

    /// @brief Checks if the drift button is being pressed
    /// @return `true` if the drift button is being pressed, `false` otherwise
    /// @details The drift button is the fourth button in the bitmask (0x08).
    /// @warning When set, the game will register a hop regardless of whether or not the
    /// acceleration button is pressed. This can lead to "successful" synchronization of ghosts
    /// which could not have been created legitimately in the first place.
    [[nodiscard]] bool drift() const {
        return !!(buttons & 0x8);
    }

    /// @brief Checks if the up trick button is being pressed
    /// @return `true` if the up @ref trick button is being pressed, `false` otherwise
    [[nodiscard]] bool trickUp() const {
        return trick == Trick::Up;
    }

    /// @brief Checks if the down trick button is being pressed
    /// @return `true` if the down @ref trick button is being pressed, `false` otherwise
    [[nodiscard]] bool trickDown() const {
        return trick == Trick::Down;
    }

    [[nodiscard]] static bool IsStickValid(f32 stick);

    /// @brief The discrete analog stick inputs in the range `[-1.0f, 1.0f]`
    static constexpr std::array<f32, 15> STICK_STATES = StickStates();
};

/// @brief Represents a stream of button inputs from a ghost file
/// @details Inputs are stored in a 2 byte tuple of the form `(input state, duration)`, where the
/// input state is the first byte and the duration (in frames) is the second byte. When fetching a
/// frame's input, this struct is responsible for tracking how much time has elapsed in the current
/// tuple and detecting when the next tuple should be read.
struct KPadGhostButtonsStream {
    EGG::RamStream buffer;  ///< The underlying buffer storing the button input tuples
    u32 currentSequence;    ///< The current input sequence being read
    u16 readSequenceFrames; ///< The number of frames elapsed in the current input tuple
    u32 state;              ///< The state of the stream (1 = active, 2 = end-of-stream)

    KPadGhostButtonsStream();
    virtual ~KPadGhostButtonsStream();

    [[nodiscard]] virtual bool readIsNewSequence() const;
    [[nodiscard]] virtual u8 readVal() const;

    [[nodiscard]] u8 readFrame();
};

/// @brief A specialized stream for button presses (not tricks)
/// @details Reads in the status for acceleration, braking, item usage, and drifting. The button
/// tuples take the following form:
/// Bitmask  | Description
///--------- | -------------
/// 0x0100   | **Accelerating**
/// 0x0200   | **Braking/Drifting**
/// 0x0400   | **Item usage**
/// 0x0800   | Set if braking/drifting pressed after pressing accelerating
/// 0x00FF   | Duration
/// @warning When bitmask 0x0800 is set, the game will register a hop regardless of whether or
/// not the acceleration button is pressed. This can lead to "successful" synchronization of
/// ghosts which could not have been created legitimately in the first place.
struct KPadGhostFaceButtonsStream final : public KPadGhostButtonsStream {
    KPadGhostFaceButtonsStream();
    ~KPadGhostFaceButtonsStream() override;
};

/// @brief A specialized stream for the analog stick
/// @details Direction tuples take the following form:
/// Bitmask    | Description
///----------- | -------------
/// 0x0F00     | Up/Down (0xE = Up, 0x0 = Down, 0x7 = Neutral)
/// 0xF000     | Left/Right (0xE = Right, 0x0 = Left, 0x7 = Neutral)
/// 0x00FF     | Duration
struct KPadGhostDirectionButtonsStream final : public KPadGhostButtonsStream {
    KPadGhostDirectionButtonsStream();
    ~KPadGhostDirectionButtonsStream() override;
};

/// @brief A specialized stream for D-Pad inputs for tricking and wheeling
/// @details Trick tuples take the following form:
/// Bitmask | Description
///-------- | -------------
/// 0x7000  | 0x0 = No trick, 0x1 = Up/Wheelie, 0x2 = Down, 0x3 = Left, 0x4 = Right
/// 0x0FFF  | Duration
struct KPadGhostTrickButtonsStream final : public KPadGhostButtonsStream {
    KPadGhostTrickButtonsStream();
    ~KPadGhostTrickButtonsStream() override;

    [[nodiscard]] bool readIsNewSequence() const override;
    [[nodiscard]] u8 readVal() const override;
};

/// @brief An abstraction for a controller object. It is associated with an input state.
class KPadController {
public:
    KPadController();
    virtual ~KPadController();

    virtual void reset(bool driftIsAuto);
    virtual void calcImpl();
    [[nodiscard]] virtual ControlSource controlSource() const;

    void calc();

    /// @beginSetters

    /// @addr{0x8051F37C}
    /// @brief Sets whether the drift is automatic or manual
    /// @param driftIsAuto `true` for automatic drift, `false` for manual
    void setDriftIsAuto(bool driftIsAuto) {
        m_driftIsAuto = driftIsAuto;
    }

    /// @endSetters

    /// @beginGetters

    /// @brief Gets the current race input state
    /// @return The current race input state, @ref m_raceInputState
    [[nodiscard]] const RaceInputState &raceInputState() const {
        return m_raceInputState;
    }

    /// @brief Gets whether the drift is automatic or manual
    /// @return The value of @ref m_driftIsAuto, which is `true` if the drift is automatic, `false`
    /// if manual
    [[nodiscard]] bool driftIsAuto() const {
        return m_driftIsAuto;
    }

    /// @endGetters

protected:
    RaceInputState m_raceInputState; ///< The current inputs from this controller.
    bool m_connected;                ///< Whether the controller is active.
    bool m_driftIsAuto;              ///< True for auto transmission, false for manual.
};

/// @brief The abstraction of a controller object but for ghost playback
/// @details The ghost data buffer is split into three sections: face buttons, analog stick, and the
/// D-Pad. Each section is an array of tuples, where each tuple contains the input state and the
/// duration of that input state. This is used to minimize data consumption given that the user is
/// not changing inputs every frame. The header of the RKG input data section is as follows:
/// Offset | Size    | Description                                         |
///------- | ------- | --------------------------------------------------- |
/// 0x00   | 2 bytes | Count of face button input tuples                   |
/// 0x02   | 2 bytes | Count of analog stick input tuples                  |
/// 0x04   | 2 bytes | Count of D-Pad input tuples                         |
/// 0x06   | 2 bytes | Unknown. Probably padding.                          |
/// 0x08   |         | End of header, beginning of face button input data. |
class KPadGhostController final : public KPadController {
public:
    KPadGhostController();
    ~KPadGhostController() override;

    void reset(bool driftIsAuto) override;
    void calcImpl() override;
    [[nodiscard]] ControlSource controlSource() const override;

    void readGhostBuffer(const u8 *buffer, bool driftIsAuto);

    /// @beginSetters

    /// @brief Sets whether the controller should accept inputs
    /// @param set `true` to accept inputs, `false` to ignore them
    /// @details Sets @ref m_acceptingInputs accordingly. Set to `true` when the countdown starts
    /// and to `false` when the race scene is destroyed.
    void setAcceptingInputs(bool set) {
        m_acceptingInputs = set;
    }

    /// @endSetters

private:
    const u8 *m_ghostBuffer; ///< Pointer to the uncompressed ghost input data buffer
    std::array<KPadGhostButtonsStream *, 3> m_buttonsStreams; ///< Array of ghost input data streams
    bool m_acceptingInputs; ///< Whether the controller is currently accepting inputs
};

/// @brief The abstraction of a controller object but for external usage
/// @details The input state is managed externally by programs interfacing with Kinoko.
class KPadHostController final : public KPadController {
public:
    KPadHostController();
    ~KPadHostController() override;

    void reset(bool driftIsAuto) override;
    [[nodiscard]] ControlSource controlSource() const override;

    /// @brief Sets the inputs of the controller
    /// @param state The input state to set
    /// @return `true` if the input state is valid, `false` otherwise
    bool setInputs(const RaceInputState &state) {
        return setInputs(state.buttons, state.stick, state.trick);
    }

    /// @brief Sets the inputs of the controller
    /// @param buttons The button inputs
    /// @param stick The stick inputs, as a 2D vector
    /// @param trick The trick input
    /// @return `true` if the input state is valid, `false` otherwise
    bool setInputs(u16 buttons, const EGG::Vector2f &stick, Trick trick) {
        m_raceInputState.buttons = buttons;
        m_raceInputState.stick = stick;
        m_raceInputState.trick = trick;

        return m_raceInputState.isValid();
    }

    /// @brief Sets the inputs of the controller
    /// @param buttons The button inputs
    /// @param stickX The stick input on the X axis
    /// @param stickY The stick input on the Y axis
    /// @param trick The trick input
    /// @return `true` if the input state is valid, `false` otherwise
    bool setInputs(u16 buttons, f32 stickX, f32 stickY, Trick trick) {
        m_raceInputState.buttons = buttons;
        m_raceInputState.stick.x = stickX;
        m_raceInputState.stick.y = stickY;
        m_raceInputState.trick = trick;

        return m_raceInputState.isValid();
    }

    /// @brief Sets the inputs of the controller
    /// @details A different name is specified to avoid any ambiguity with the parameters.
    /// @param buttons The button inputs
    /// @param stickXRaw The 7-centered raw stick input on the X axis
    /// @param stickYRaw The 7-centered raw stick input on the Y axis
    /// @param trick The trick input
    /// @return `true` if the input state is valid, `false` otherwise
    bool setInputsRawStick(u16 buttons, u8 stickXRaw, u8 stickYRaw, Trick trick) {
        return setInputs(buttons, RawStickToState(stickXRaw), RawStickToState(stickYRaw), trick);
    }

    /// @brief Sets the inputs of the controller
    /// @details A different name is specified to avoid any ambiguity with the parameters.
    /// @param buttons The button inputs
    /// @param stickXRaw The 0-centered raw stick input on the X axis
    /// @param stickYRaw The 0-centered raw stick input on the Y axis
    /// @param trick The trick input
    /// @return `true` if the input state is valid, `false` otherwise
    bool setInputsRawStickZeroCenter(u16 buttons, s8 stickXRaw, s8 stickYRaw, Trick trick) {
        return setInputsRawStick(buttons, stickXRaw + 7, stickYRaw + 7, trick);
    }
};

/// @brief A wrapper class which holds a @ref KPadController and manages a player's input state
class KPad {
public:
    KPad();
    virtual ~KPad();

    void calc();
    void reset();

    /// @beginGetters

    /// @brief Gets the current input state of the pad
    /// @return The current input state of the pad, @ref m_currentInputState
    [[nodiscard]] const RaceInputState &currentState() const {
        return m_currentInputState;
    }

    /// @brief Gets the last input state of the pad
    /// @return The last input state of the pad, @ref m_lastInputState
    [[nodiscard]] const RaceInputState &lastState() const {
        return m_lastInputState;
    }

    /// @brief Checks if the drift is set to automatic
    /// @return `true` if the drift is automatic, `false` otherwise
    [[nodiscard]] bool driftIsAuto() const {
        return m_controller->driftIsAuto();
    }

    /// @endGetters

protected:
    KPadController *m_controller;       ///< Pointer to the associated controller
    RaceInputState m_currentInputState; ///< The current input state of the pad
    RaceInputState m_lastInputState;    ///< Last frame's input state, to determine changes in state
};

/// @brief A specialized KPad for player input, as opposed to CPU players for example
class KPadPlayer final : public KPad {
public:
    KPadPlayer();
    ~KPadPlayer() override;

    void setGhostController(KPadGhostController *controller, const u8 *inputs, bool driftIsAuto);
    void setHostController(KPadHostController *controller, bool driftIsAuto);

    void startGhostProxy();
    void endGhostProxy();

private:
    u8 m_ghostBuffer[RKG_UNCOMPRESSED_INPUT_DATA_SECTION_SIZE]; ///< Buffer storing ghost input data
};

} // namespace Kinoko::System
