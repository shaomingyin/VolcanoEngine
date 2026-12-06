#include <gtest/gtest.h>

#include <Volcano/Simulation/Input.h>

using Volcano::Simulation::Input;

TEST(SimulationInput, TracksKeysButtonsAndFocusLoss) {
    Input input;
    using Event = Input::Event;
    int released = 0;
    int mouseReleased = 0;
    QObject::connect(&input, &Input::mouseReleased, &input, [&](int button, const QPointF&) {
        if (button == Qt::LeftButton) ++mouseReleased;
    });
    QObject::connect(&input, &Input::keyReleased, &input, [&](int, bool repeat) { if (!repeat) ++released; });
    input.handle({Event::Type::KeyPress, Qt::Key_A, {}, {}, Qt::ShiftModifier, false});
    EXPECT_TRUE(input.isKeyDown(Qt::Key_A));
    input.handle({Event::Type::KeyRelease, Qt::Key_A, {}, {}, Qt::ShiftModifier, true});
    EXPECT_TRUE(input.isKeyDown(Qt::Key_A));
    input.handle({Event::Type::MousePress, Qt::LeftButton, QPointF(10, 20), {}, Qt::ShiftModifier, false});
    EXPECT_TRUE(input.isMouseButtonDown(Qt::LeftButton));
    EXPECT_EQ(input.mousePosition(), QPointF(10, 20));
    input.handle({Event::Type::FocusLost, 0, {}, {}, 0, false});
    EXPECT_FALSE(input.isKeyDown(Qt::Key_A));
    EXPECT_FALSE(input.isMouseButtonDown(Qt::LeftButton));
    EXPECT_EQ(input.modifiers(), 0);
    EXPECT_EQ(released, 1);
    EXPECT_EQ(mouseReleased, 1);
}

TEST(SupportInput, EmitsWheelAndTracksPositionAndModifiers) {
    Input input;
    QPointF delta;
    QObject::connect(&input, &Input::wheelMoved, &input, [&](const QPointF& value, const QPointF&) { delta = value; });
    using Event = Input::Event;
    input.handle({Event::Type::Wheel, 0, QPointF(7, 9), QPointF(0, 120), Qt::ControlModifier, false});
    EXPECT_EQ(input.mousePosition(), QPointF(7, 9));
    EXPECT_EQ(input.modifiers(), Qt::ControlModifier);
    EXPECT_EQ(delta, QPointF(0, 120));
}

TEST(SupportInput, DispatchesAndManagesEventBindings) {
    Input input;
    using Event = Input::Event;
    int spaceCount = 0;
    int ctrlSCount = 0;
    int focusLostCount = 0;

    EXPECT_EQ(input.bind(Event::Type::KeyPress, nullptr), Input::invalidBindingId);
    const auto spaceId = input.bind(Event::Type::KeyPress, Qt::Key_Space, [&](const Event&) { ++spaceCount; });
    const auto ctrlSId = input.bind(Event::Type::KeyPress, Qt::Key_S, Qt::ControlModifier,
                                    [&](const Event&) { ++ctrlSCount; });
    input.bind(Event::Type::FocusLost, [&](const Event&) { ++focusLostCount; });
    EXPECT_EQ(input.bindingCount(), 3u);

    input.handle({Event::Type::KeyPress, Qt::Key_Space, {}, {}, Qt::NoModifier, false});
    input.handle({Event::Type::KeyPress, Qt::Key_S, {}, {}, Qt::NoModifier, false});
    input.handle({Event::Type::KeyPress, Qt::Key_S, {}, {}, Qt::ControlModifier, false});
    input.handle({Event::Type::FocusLost, 0, {}, {}, 0, false});

    EXPECT_EQ(spaceCount, 1);
    EXPECT_EQ(ctrlSCount, 1);
    EXPECT_EQ(focusLostCount, 1);

    EXPECT_TRUE(input.unbind(spaceId));
    EXPECT_FALSE(input.unbind(spaceId));
    input.handle({Event::Type::KeyPress, Qt::Key_Space, {}, {}, Qt::NoModifier, false});
    EXPECT_EQ(spaceCount, 1);

    Input::BindingId selfUnbindId = Input::invalidBindingId;
    selfUnbindId = input.bind(Event::Type::MouseMove, [&](const Event&) {
        EXPECT_TRUE(input.unbind(selfUnbindId));
    });
    input.handle({Event::Type::MouseMove, 0, QPointF(1, 2), {}, 0, false});
    EXPECT_FALSE(input.unbind(selfUnbindId));

    EXPECT_TRUE(input.unbind(ctrlSId));
    input.clearBindings();
    EXPECT_EQ(input.bindingCount(), 0u);
}
