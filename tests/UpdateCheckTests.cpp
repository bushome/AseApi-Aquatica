// Stand-alone test for the update check's version and reply handling. Needs neither the game nor Windows:
//   cl /nologo /std:c++20 /EHsc /I..\version\Core\Private /I..\version\Core\Public UpdateCheckTests.cpp
//   g++ -std=c++20 -I../version/Core/Private -I../version/Core/Public UpdateCheckTests.cpp
#include <cstdio>

#include "UpdateCheckLogic.h"

using namespace API::UpdateCheck;

namespace
{
	int failures = 0;

	void Expect(bool ok, const char* what)
	{
		std::printf("%s  %s\n", ok ? "ok    " : "FAILED", what);
		failures += !ok;
	}

	bool Newer(const char* release, const char* installed)
	{
		return IsNewer(*ParseVersion(release), *ParseVersion(installed));
	}
}

int main()
{
	Expect(ToString(*ParseVersion("3.56-bb.3")) == "3.56-bb.3", "a label survives parsing");
	for (const char* bad : {"", "3.56", "3.56-bb", "3.56-bb.", "3.56-.3", "3.56-BB.3", "3.56-bb.3 ", " 3.56-bb.3", "v3.56-bb.3",
	                        "3.56-bb.3\n@everyone", "3.56-bb.3-rc1", "3.56-bb.-1", "3.56-bb.12345678901", "3.56-toolongline.1"})
		Expect(!ParseVersion(bad), (std::string("refused: '") + bad + "'").c_str());

	Expect(Newer("3.56-bb.4", "3.56-bb.3"), "a later build is newer");
	Expect(Newer("3.56-bb.10", "3.56-bb.9"), "build 10 is newer than 9");
	Expect(Newer("3.57-bb.1", "3.56-bb.9"), "a later AseApi version is newer");
	Expect(!Newer("3.56-bb.3", "3.56-bb.3"), "the same build is not newer");
	Expect(!Newer("3.56-bb.2", "3.56-bb.3"), "an earlier build is not newer");
	Expect(!Newer("3.56-pa.9", "3.56-bb.3"), "the other line's build is not newer");

	Expect(ToString(*ParseLatestRelease(R"({"id":1,"tag_name":"v3.56-bb.4","draft":false,"body":"x"})")) == "3.56-bb.4",
	       "GitHub's reply is read");
	for (const char* bad : {"", "null", "[]", "{}", "<html>", R"({"tag_name":4})", R"({"tag_name":""})", R"({"tag_name":"3.56-bb.4"})",
	                        R"({"tag_name":"vnext"})", R"({"tag_name":"v3.56-bb.4")"})
		Expect(!ParseLatestRelease(bad), (std::string("refused reply: ") + bad).c_str());

	const std::string notice = Notice(*ParseVersion("3.56-bb.4"), "3.56-bb.3", "bushome/AseApi-Aquatica");
	Expect(notice == "AseApi 3.56-bb.4 is available, this server runs 3.56-bb.3 - "
	       "https://github.com/bushome/AseApi-Aquatica/releases/tag/v3.56-bb.4", "the notice");
	Expect(DiscordMessage("a \"b\"") == R"({"content":"a \"b\""})", "the Discord message is valid JSON");

	std::printf("%d failed\n", failures);
	return failures != 0;
}
