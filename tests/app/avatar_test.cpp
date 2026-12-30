// The avatar: the picture's squares, and the packages' icons, which are the same picture.
import std;
import mcpplibs.mtest;
import luban.os;

using namespace mcpplibs::mtest;
using namespace luban::os;

UTest Avatar__ARunOfOneColourIsOneRectangle{"Avatar.ARunOfOneColourIsOneRectangle", tag{"avatar"}, [] {
    const auto outline = avatar_squares(Face::resting, 'o');
    expect(outline.starts_with("M3 1h1v1h-1Z M12 1h1v1h-1Z") || outline.starts_with("M3 1h1v1h-1ZM12 1h1v1h-1Z")) << outline;
    expect(avatar_squares(Face::resting, 'w') != avatar_squares(Face::looking, 'w')) << "it looks another way";
    expect(avatar_squares(Face::asleep, 'w').empty()) << "its eyes are shut";
    expect(face_of(face_name(Face::glad)) == Face::glad && face_of("nothing") == Face::resting);
}};

namespace {
// A file of the repository's, from its root or from the test's own directory.
std::string kept(const std::filesystem::path& at) {
    std::ifstream file(std::filesystem::exists(at) ? at : std::filesystem::path("..") / at, std::ios::binary);
    std::string out((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    std::erase(out, '\r');
    return out;
}
}  // namespace

UTest Avatar__TheIconsAreThePicture{"Avatar.TheIconsAreThePicture", tag{"avatar"}, [] {
    expect(kept("assets/luban-os.svg") == avatar_svg()) << std::format("assets/luban-os.svg is to be:\n{}", avatar_svg());
    expect(kept("shells/android/res/drawable/ic_launcher.xml") == avatar_drawable()) << std::format("the launcher's drawable is to be:\n{}", avatar_drawable());
}};
