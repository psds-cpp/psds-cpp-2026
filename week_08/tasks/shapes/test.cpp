#include <gtest/gtest.h>

#include <memory>
#include <numbers>
#include <sstream>
#include <type_traits>
#include <vector>

#include "shapes.cpp"

namespace {

constexpr double THRESHOLD = 1e-9;

}  // namespace

TEST(ShapeInterfaceTest, BaseIsAbstract) {
    EXPECT_TRUE(std::is_abstract_v<Shape>);
}

TEST(ShapeInterfaceTest, BaseHasVirtualDestructor) {
    EXPECT_TRUE(std::has_virtual_destructor_v<Shape>);
}

TEST(ShapeInterfaceTest, NameIsPolymorphic) {
    Circle c(1.0);
    const Shape& s = c;
    EXPECT_EQ(s.Name(), "circle");
}

TEST(ShapeNamesTest, LowercaseClassNames) {
    EXPECT_EQ(Circle(1.0).Name(), "circle");
    EXPECT_EQ(Rectangle(1.0, 1.0).Name(), "rectangle");
    EXPECT_EQ(Triangle(3, 4, 5).Name(), "triangle");
}

TEST(ShapeIdTest, StartsAtOneAndIncrements) {
    Circle a(1.0);
    Rectangle b(1.0, 1.0);
    Triangle c(3, 4, 5);
    EXPECT_EQ(a.Id() + 1, b.Id());
    EXPECT_EQ(b.Id() + 1, c.Id());
}

TEST(ShapeIdTest, IdsIgnoreShapeType) {
    std::vector<std::unique_ptr<Shape>> shapes;
    shapes.push_back(std::make_unique<Triangle>(3, 4, 5));
    shapes.push_back(std::make_unique<Circle>(2.0));
    EXPECT_EQ(shapes[1]->Id(), shapes[0]->Id() + 1);
}

TEST(ShapeIdTest, CopyConstructionGetsNewId) {
    Circle original(1.0);
    Circle copy = original;
    EXPECT_NE(copy.Id(), original.Id());
    EXPECT_EQ(copy.Id(), original.Id() + 1);
}

TEST(ShapeIdTest, CopyAssignmentKeepsLeftId) {
    Circle left(1.0);
    Circle right(5.0);
    const int left_id = left.Id();
    left = right;
    EXPECT_EQ(left.Id(), left_id);
    EXPECT_NEAR(left.Area(), right.Area(), THRESHOLD);
}

TEST(ShapeIdTest, CopyAssignmentCopiesFields) {
    Rectangle a(2.0, 3.0);
    Rectangle b(10.0, 10.0);
    a = b;
    EXPECT_NEAR(a.Area(), 100.0, THRESHOLD);
}

TEST(ShapeAreaTest, Circle) {
    EXPECT_NEAR(Circle(1.0).Area(), std::numbers::pi, 1e-9);
    EXPECT_NEAR(Circle(2.0).Area(), 4 * std::numbers::pi, 1e-9);
}

TEST(ShapeAreaTest, Rectangle) {
    EXPECT_NEAR(Rectangle(2.0, 3.0).Area(), 6.0, THRESHOLD);
}

TEST(ShapeAreaTest, TriangleHeron) {
    EXPECT_NEAR(Triangle(3, 4, 5).Area(), 6.0, THRESHOLD);
    EXPECT_NEAR(Triangle(2, 2, 2).Area(), std::sqrt(3.0), THRESHOLD);
}

TEST(ShapeInvalidParamsTest, CircleZeroRadius) {
    Circle c(0.0);
    EXPECT_NEAR(c.Area(), 0.0, THRESHOLD);
    EXPECT_EQ(c.Name(), "circle");
}

TEST(ShapeInvalidParamsTest, CircleNegativeRadius) {
    Circle c(-3.0);
    EXPECT_NEAR(c.Area(), 0.0, THRESHOLD);
}

TEST(ShapeInvalidParamsTest, RectangleNonPositiveSide) {
    EXPECT_NEAR(Rectangle(0.0, 5.0).Area(), 0.0, THRESHOLD);
    EXPECT_NEAR(Rectangle(5.0, -1.0).Area(), 0.0, THRESHOLD);
    EXPECT_NEAR(Rectangle(-2.0, -2.0).Area(), 0.0, THRESHOLD);
}

TEST(ShapeInvalidParamsTest, TriangleBrokenInequality) {
    EXPECT_NEAR(Triangle(1, 2, 10).Area(), 0.0, THRESHOLD);
}

TEST(ShapeInvalidParamsTest, TriangleNonPositiveSide) {
    EXPECT_NEAR(Triangle(0, 4, 5).Area(), 0.0, THRESHOLD);
    EXPECT_NEAR(Triangle(-3, 4, 5).Area(), 0.0, THRESHOLD);
}

TEST(ShapeInvalidParamsTest, ObjectStillGetsId) {
    Circle bad(-1.0);
    Circle good(1.0);
    EXPECT_EQ(bad.Id() + 1, good.Id());
}

TEST(ShapeOstreamTest, Format) {
    Circle c(1.0);
    std::ostringstream out;
    out << c;
    std::ostringstream expected;
    expected << "circle: id=" << c.Id() << ", area=" << c.Area();
    EXPECT_EQ(out.str(), expected.str());
}

TEST(ShapeOstreamTest, RectangleFormat) {
    Rectangle r(2.0, 3.0);
    std::ostringstream out;
    out << r;
    EXPECT_EQ(out.str(), "rectangle: id=" + std::to_string(r.Id()) + ", area=6");
}

TEST(ShapeOstreamTest, PolymorphicThroughBase) {
    Triangle t(3, 4, 5);
    const Shape& s = t;
    std::ostringstream out;
    out << s;
    EXPECT_EQ(out.str(), "triangle: id=" + std::to_string(t.Id()) + ", area=6");
}

TEST(ShapeOstreamTest, ZeroObjectFormat) {
    Circle c(-1.0);
    std::ostringstream out;
    out << c;
    EXPECT_EQ(out.str(), "circle: id=" + std::to_string(c.Id()) + ", area=0");
}

TEST(FindByIdTest, FoundInUniquePtrVector) {
    std::vector<std::unique_ptr<Shape>> shapes;
    shapes.push_back(std::make_unique<Circle>(1.0));
    shapes.push_back(std::make_unique<Rectangle>(2.0, 3.0));
    const int rect_id = shapes[1]->Id();
    const Shape* found = FindById(shapes, rect_id);
    ASSERT_NE(found, nullptr);
    EXPECT_EQ(found->Name(), "rectangle");
    EXPECT_EQ(found, shapes[1].get());
}

TEST(FindByIdTest, NotFoundReturnsNullptr) {
    std::vector<std::unique_ptr<Shape>> shapes;
    shapes.push_back(std::make_unique<Circle>(1.0));
    EXPECT_EQ(FindById(shapes, 100000), nullptr);
}

TEST(FindByIdTest, EmptyContainer) {
    std::vector<std::unique_ptr<Shape>> shapes;
    EXPECT_EQ(FindById(shapes, 1), nullptr);
}

TEST(FindByIdTest, RawPointerContainer) {
    Circle c(1.0);
    Rectangle r(2.0, 2.0);
    std::vector<Shape*> shapes{&c, &r};
    EXPECT_EQ(FindById(shapes, r.Id()), &r);
}

TEST(FindByIdTest, SharedPtrContainer) {
    auto t = std::make_shared<Triangle>(3, 4, 5);
    std::vector<std::shared_ptr<Shape>> shapes{t};
    EXPECT_EQ(FindById(shapes, t->Id()), t.get());
}

TEST(TotalAreaTest, SumsAreas) {
    std::vector<std::unique_ptr<Shape>> shapes;
    shapes.push_back(std::make_unique<Rectangle>(2.0, 3.0));
    shapes.push_back(std::make_unique<Triangle>(3, 4, 5));
    EXPECT_NEAR(TotalArea(shapes), 12.0, THRESHOLD);
}

TEST(TotalAreaTest, EmptyIsZero) {
    std::vector<std::unique_ptr<Shape>> shapes;
    EXPECT_NEAR(TotalArea(shapes), 0.0, THRESHOLD);
}

TEST(TotalAreaTest, IncludesZeroObjects) {
    std::vector<Shape*> shapes;
    Rectangle ok(2.0, 3.0);
    Rectangle zero(-1.0, 3.0);
    shapes.push_back(&ok);
    shapes.push_back(&zero);
    EXPECT_NEAR(TotalArea(shapes), 6.0, THRESHOLD);
}

TEST(TriangleDegenerate, TriangleOnLineIsZero) {
    EXPECT_NEAR(Triangle(1, 2, 3).Area(), 0.0, THRESHOLD);
    EXPECT_NEAR(Triangle(1, 1, 2).Area(), 0.0, THRESHOLD);
}

TEST(ShapeCopyTest, RectangleAndTriangleGetNewId) {
    Rectangle r(2.0, 3.0);
    Rectangle r_copy = r;
    Triangle t(3, 4, 5);
    Triangle t_copy = t;
    EXPECT_EQ(r_copy.Id(), r.Id() + 1);
    EXPECT_EQ(t_copy.Id(), t.Id() + 1);
    EXPECT_NEAR(r_copy.Area(), 6.0, THRESHOLD);
    EXPECT_NEAR(t_copy.Area(), 6.0, THRESHOLD);
}

TEST(ShapeCopyTest, AssignmentKeepsLeftIdForAllTypes) {
    Rectangle r_left(1.0, 1.0);
    Rectangle r_right(2.0, 5.0);
    const int r_id = r_left.Id();
    r_left = r_right;
    EXPECT_EQ(r_left.Id(), r_id);
    EXPECT_NEAR(r_left.Area(), 10.0, THRESHOLD);

    Triangle t_left(3, 4, 5);
    Triangle t_right(2, 2, 2);
    const int t_id = t_left.Id();
    t_left = t_right;
    EXPECT_EQ(t_left.Id(), t_id);
    EXPECT_NEAR(t_left.Area(), std::sqrt(3.0), THRESHOLD);
}

TEST(ShapeCopyTest, SelfAssignmentKeepsState) {
    Triangle t(3, 4, 5);
    const int id = t.Id();
    Shape& alias = t;
    t = static_cast<Triangle&>(alias);
    EXPECT_EQ(t.Id(), id);
    EXPECT_NEAR(t.Area(), 6.0, THRESHOLD);
}
