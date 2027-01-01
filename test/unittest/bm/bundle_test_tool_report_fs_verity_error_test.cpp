/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <gtest/gtest.h>

#include <fcntl.h>
#include <cerrno>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <new>
#include <sys/stat.h>
#include <unistd.h>

#include <fstream>
#include <string>
#include <vector>

#define private public
#define protected public
#include "bundle_test_tool.h"
#undef protected
#undef private

#include "appexecfwk_errors.h"

using namespace testing::ext;
using namespace OHOS;
using namespace OHOS::AppExecFwk;

namespace OHOS {
namespace {
constexpr const char *TEST_CMD = "FsVerityEvent";
}

class BundleTestToolReportFsVerityErrorTest : public testing::Test {
public:
    void SetUp() override
    {
        optind = 0;
    }

    void TearDown() override
    {
        optind = 0;
        if (!tempPath_.empty()) {
            unlink(tempPath_.c_str());
            tempPath_.clear();
        }
    }

    bool CreateTempFile(std::string &path)
    {
        std::vector<std::string> tmpDir;
        const char *envTmp = getenv("TMPDIR");
        if (envTmp != nullptr && envTmp[0] != '\0') {
            tmpDir.emplace_back(envTmp);
        }
        tmpDir.emplace_back("/tmp");
        tmpDir.emplace_back("/data/local/tmp");
        tmpDir.emplace_back(".");
        lastError_.clear();
        for (const auto &dir : tmpDir) {
            std::string tmplStr = dir + "/btt_fsverity_XXXXXX";
            std::vector<char> tmpl(tmplStr.begin(), tmplStr.end());
            tmpl.push_back('\0');
            int fd = mkstemp(tmpl.data());
            if (fd < 0) {
                lastError_ += dir + ":mkstemp:" + std::to_string(errno) + " ";
                continue;
            }
            close(fd);
            path = tmpl.data();
            std::ofstream ofs(path);
            ofs << "bundle_test_tool fsverity stub";
            if (!ofs.good()) {
                lastError_ += dir + ":ofstream:" + std::to_string(errno) + " ";
                continue;
            }
            return true;
        }
        return false;
    }

    const std::string &GetCreateTempFileError() const
    {
        return lastError_;
    }

    bool GetInode(const std::string &path, ino_t &ino)
    {
        struct stat st = {};
        if (stat(path.c_str(), &st) != 0) {
            return false;
        }
        ino = st.st_ino;
        return true;
    }

private:
    std::string tempPath_;
    std::string lastError_;
};

/**
 * @tc.number: Bundle_Test_Tool_Report_Fs_Verity_Error_0100
 * @tc.name: ParseReportFsVerityErrorOptions
 * @tc.desc: No option is rejected with the help message.
 */
HWTEST_F(BundleTestToolReportFsVerityErrorTest, Bundle_Test_Tool_Report_Fs_Verity_Error_0100,
    Function | MediumTest | TestSize.Level1)
{
    char *argv[] = {
        const_cast<char *>("bundle_test_tool"),
        const_cast<char *>(TEST_CMD),
    };
    BundleTestTool command(sizeof(argv) / sizeof(argv[0]), argv);
    std::string filePath;
    ErrCode result = command.ParseReportFsVerityErrorOptions(filePath);

    EXPECT_EQ(result, ERR_INVALID_VALUE);
    EXPECT_TRUE(filePath.empty());
    EXPECT_NE(command.resultReceiver_.find("usage: bundle_test_tool FsVerityEvent"), std::string::npos);
}

/**
 * @tc.number: Bundle_Test_Tool_Report_Fs_Verity_Error_0200
 * @tc.name: ParseReportFsVerityErrorOptions
 * @tc.desc: -h prints the help message and rejects the command.
 */
HWTEST_F(BundleTestToolReportFsVerityErrorTest, Bundle_Test_Tool_Report_Fs_Verity_Error_0200,
    Function | MediumTest | TestSize.Level1)
{
    char *argv[] = {
        const_cast<char *>("bundle_test_tool"),
        const_cast<char *>(TEST_CMD),
        const_cast<char *>("-h"),
    };
    BundleTestTool command(sizeof(argv) / sizeof(argv[0]), argv);
    std::string filePath;
    ErrCode result = command.ParseReportFsVerityErrorOptions(filePath);

    EXPECT_EQ(result, ERR_INVALID_VALUE);
    EXPECT_NE(command.resultReceiver_.find("usage: bundle_test_tool FsVerityEvent"), std::string::npos);
}

/**
 * @tc.number: Bundle_Test_Tool_Report_Fs_Verity_Error_0300
 * @tc.name: ParseReportFsVerityErrorOptions
 * @tc.desc: An empty -p value is rejected.
 */
HWTEST_F(BundleTestToolReportFsVerityErrorTest, Bundle_Test_Tool_Report_Fs_Verity_Error_0300,
    Function | MediumTest | TestSize.Level1)
{
    char *argv[] = {
        const_cast<char *>("bundle_test_tool"),
        const_cast<char *>(TEST_CMD),
        const_cast<char *>("-p"),
        const_cast<char *>(""),
    };
    BundleTestTool command(sizeof(argv) / sizeof(argv[0]), argv);
    std::string filePath;
    ErrCode result = command.ParseReportFsVerityErrorOptions(filePath);

    EXPECT_EQ(result, ERR_INVALID_VALUE);
    EXPECT_TRUE(filePath.empty());
}

/**
 * @tc.number: Bundle_Test_Tool_Report_Fs_Verity_Error_0400
 * @tc.name: ParseReportFsVerityErrorOptions
 * @tc.desc: A valid -p path is accepted and stored.
 */
HWTEST_F(BundleTestToolReportFsVerityErrorTest, Bundle_Test_Tool_Report_Fs_Verity_Error_0400,
    Function | MediumTest | TestSize.Level1)
{
    std::string path;
    ASSERT_TRUE(CreateTempFile(path)) << "CreateTempFile failed, deatil: " << GetCreateTempFileError();
    char *argv[] = {
        const_cast<char *>("bundle_test_tool"),
        const_cast<char *>(TEST_CMD),
        const_cast<char *>("-p"),
        const_cast<char *>(path.c_str()),
    };
    BundleTestTool command(sizeof(argv) / sizeof(argv[0]), argv);
    std::string filePath;
    ErrCode result = command.ParseReportFsVerityErrorOptions(filePath);

    EXPECT_EQ(result, ERR_OK);
    EXPECT_EQ(filePath, path);
}

/**
 * @tc.number: Bundle_Test_Tool_Report_Fs_Verity_Error_0500
 * @tc.name: BuildFsVerityEventMsg
 * @tc.desc: A nonexistent path fails at open() with a clear error.
 */
HWTEST_F(BundleTestToolReportFsVerityErrorTest, Bundle_Test_Tool_Report_Fs_Verity_Error_0500,
    Function | MediumTest | TestSize.Level1)
{
    std::string nonexistent = "/tmp/btt_fsverity_does_not_exist_" + std::to_string(getpid());
    unlink(nonexistent.c_str());
    BundleTestTool command(0, nullptr);
    std::string msg;
    ErrCode result = command.BuildFsVerityEventMsg(nonexistent, msg);

    EXPECT_EQ(result, ERR_INVALID_VALUE);
    EXPECT_TRUE(msg.empty());
    EXPECT_NE(command.resultReceiver_.find("failed to open file"), std::string::npos);
}

/**
 * @tc.number: Bundle_Test_Tool_Report_Fs_Verity_Error_0600
 * @tc.name: BuildFsVerityEventMsg
 * @tc.desc: A real file's inode is read via fstat() and filled into the MSG vnode field.
 *           This exercises the open()+fstat()+MSG construction path on host without the
 *           hisysevent service; the hisysevent dispatch itself is covered by module/system
 *           tests on device.
 */
HWTEST_F(BundleTestToolReportFsVerityErrorTest, Bundle_Test_Tool_Report_Fs_Verity_Error_0600,
    Function | MediumTest | TestSize.Level1)
{
    std::string path;
    ASSERT_TRUE(CreateTempFile(path)) << "CreateTempFile failed, deatil: " << GetCreateTempFileError();
    ino_t ino = 0;
    ASSERT_TRUE(GetInode(path, ino));

    BundleTestTool command(0, nullptr);
    std::string msg;
    ErrCode result = command.BuildFsVerityEventMsg(path, msg);

    EXPECT_EQ(result, ERR_OK);
    EXPECT_NE(msg.find("FS verity:check descriptor failed,vnode["), std::string::npos);
    EXPECT_NE(msg.find(std::to_string(ino)), std::string::npos);
    EXPECT_NE(msg.find("err=E_HM_INVAL"), std::string::npos);
}

/**
 * @tc.number: Bundle_Test_Tool_Report_Fs_Verity_Error_0700
 * @tc.name: RunAsReportFsVerityError
 * @tc.desc: Missing -p is rejected with the help message and no hisysevent reporting.
 */
HWTEST_F(BundleTestToolReportFsVerityErrorTest, Bundle_Test_Tool_Report_Fs_Verity_Error_0700,
    Function | MediumTest | TestSize.Level1)
{
    char *argv[] = {
        const_cast<char *>("bundle_test_tool"),
        const_cast<char *>(TEST_CMD),
    };
    BundleTestTool command(sizeof(argv) / sizeof(argv[0]), argv);
    ErrCode result = command.RunAsReportFsVerityError();

    EXPECT_EQ(result, ERR_INVALID_VALUE);
    EXPECT_NE(command.resultReceiver_.find("usage: bundle_test_tool FsVerityEvent"), std::string::npos);
}
}  // namespace OHOS
