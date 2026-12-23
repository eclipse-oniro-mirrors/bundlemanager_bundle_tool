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

#include <new>
#include <unistd.h>

#define private public
#define protected public
#include "bundle_test_tool.h"
#undef protected
#undef private

#include "appexecfwk_errors.h"
#include "bundle_constants.h"
#include "launch_service.h"
#include "mock_bundle_mgr_host.h"

using namespace testing::ext;
using namespace OHOS;
using namespace OHOS::AppExecFwk;

namespace OHOS {
namespace {
const std::string TEST_BUNDLE_NAME = "com.example.launch.service";
const std::string TEST_MODULE_NAME = "entry";
constexpr int32_t TEST_USER_ID = 101;
const std::string TEST_DEVELOPER_ID = "developer-id";
const std::string TEST_APP_IDENTIFIER = "app-identifier";
const std::string TEST_SERVICE_NAME = "agent-svc";
const std::string TEST_SERVICE_BINARY_PATH = "/bin/agent_svc";
}

class GetLaunchServicesBundleMgrHost : public MockBundleMgrHost {
public:
    ErrCode GetLaunchServices(const std::string &bundleName, const std::string &moduleName,
        int32_t userId, LaunchServicesResult &result) override
    {
        called_ = true;
        bundleName_ = bundleName;
        moduleName_ = moduleName;
        userId_ = userId;
        result = launchServicesResult_;
        return result_;
    }

    bool called_ = false;
    std::string bundleName_;
    std::string moduleName_;
    int32_t userId_ = Constants::UNSPECIFIED_USERID;
    ErrCode result_ = ERR_OK;
    LaunchServicesResult launchServicesResult_;
};

class BundleTestToolGetLaunchServicesTest : public testing::Test {
public:
    void SetUp() override
    {
        optind = 0;
        mgrHost_ = sptr<GetLaunchServicesBundleMgrHost>(
            new (std::nothrow) GetLaunchServicesBundleMgrHost());
        ASSERT_NE(mgrHost_, nullptr);
        mgrProxy_ = iface_cast<IBundleMgr>(mgrHost_->AsObject());
        ASSERT_NE(mgrProxy_, nullptr);
    }

    void TearDown() override
    {
        optind = 0;
    }

    void SetMgrProxy(BundleTestTool &command) const
    {
        command.SetBundleMgrProxy(mgrProxy_);
    }

    sptr<GetLaunchServicesBundleMgrHost> mgrHost_;
    sptr<IBundleMgr> mgrProxy_;
};

/**
 * @tc.number: Bundle_Test_Tool_Get_Launch_Services_0100
 * @tc.name: RunAsGetLaunchServices
 * @tc.desc: The command forwards bundle name, module name and user id to IBundleMgr and
 *           prints every launch service field, including the agent type string.
 */
HWTEST_F(BundleTestToolGetLaunchServicesTest, Bundle_Test_Tool_Get_Launch_Services_0100,
    Function | MediumTest | TestSize.Level1)
{
    LaunchService launchService;
    launchService.name = TEST_SERVICE_NAME;
    launchService.binaryPath = TEST_SERVICE_BINARY_PATH;
    launchService.runAtLoad = true;
    launchService.keepAlive = false;
    launchService.provideIpcService = true;
    launchService.activeOnInstall = true;
    launchService.type = LaunchServiceType::AGENT;
    mgrHost_->launchServicesResult_.developerId = TEST_DEVELOPER_ID;
    mgrHost_->launchServicesResult_.appIdentifier = TEST_APP_IDENTIFIER;
    mgrHost_->launchServicesResult_.launchServices.emplace_back(launchService);

    char *argv[] = {
        const_cast<char *>("bundle_test_tool"),
        const_cast<char *>("getLaunchServices"),
        const_cast<char *>("-n"),
        const_cast<char *>(TEST_BUNDLE_NAME.c_str()),
        const_cast<char *>("-m"),
        const_cast<char *>(TEST_MODULE_NAME.c_str()),
        const_cast<char *>("-u"),
        const_cast<char *>("101"),
    };
    BundleTestTool command(sizeof(argv) / sizeof(argv[0]), argv);
    SetMgrProxy(command);

    ErrCode result = command.RunAsGetLaunchServices();

    EXPECT_EQ(result, ERR_OK);
    EXPECT_TRUE(mgrHost_->called_);
    EXPECT_EQ(mgrHost_->bundleName_, TEST_BUNDLE_NAME);
    EXPECT_EQ(mgrHost_->moduleName_, TEST_MODULE_NAME);
    EXPECT_EQ(mgrHost_->userId_, TEST_USER_ID);
    EXPECT_NE(command.resultReceiver_.find("getLaunchServices successfully"), std::string::npos);
    EXPECT_NE(command.resultReceiver_.find("developerId: " + TEST_DEVELOPER_ID), std::string::npos);
    EXPECT_NE(command.resultReceiver_.find("appIdentifier: " + TEST_APP_IDENTIFIER), std::string::npos);
    EXPECT_NE(command.resultReceiver_.find("name: " + TEST_SERVICE_NAME), std::string::npos);
    EXPECT_NE(command.resultReceiver_.find("binaryPath: " + TEST_SERVICE_BINARY_PATH), std::string::npos);
    EXPECT_NE(command.resultReceiver_.find("runAtLoad: 1"), std::string::npos);
    EXPECT_NE(command.resultReceiver_.find("keepAlive: 0"), std::string::npos);
    EXPECT_NE(command.resultReceiver_.find("provideIpcService: 1"), std::string::npos);
    EXPECT_NE(command.resultReceiver_.find("activeOnInstall: 1"), std::string::npos);
    EXPECT_NE(command.resultReceiver_.find("type: agent"), std::string::npos);
}

/**
 * @tc.number: Bundle_Test_Tool_Get_Launch_Services_0200
 * @tc.name: RunAsGetLaunchServices
 * @tc.desc: A daemon type service without activeOnInstall is printed with the daemon
 *           type string and a zero activeOnInstall value.
 */
HWTEST_F(BundleTestToolGetLaunchServicesTest, Bundle_Test_Tool_Get_Launch_Services_0200,
    Function | MediumTest | TestSize.Level1)
{
    LaunchService launchService;
    launchService.name = TEST_SERVICE_NAME;
    launchService.binaryPath = TEST_SERVICE_BINARY_PATH;
    launchService.type = LaunchServiceType::DAEMON;
    launchService.activeOnInstall = false;
    mgrHost_->launchServicesResult_.launchServices.emplace_back(launchService);

    char *argv[] = {
        const_cast<char *>("bundle_test_tool"),
        const_cast<char *>("getLaunchServices"),
        const_cast<char *>("-n"),
        const_cast<char *>(TEST_BUNDLE_NAME.c_str()),
        const_cast<char *>("-m"),
        const_cast<char *>(TEST_MODULE_NAME.c_str()),
        const_cast<char *>("-u"),
        const_cast<char *>("101"),
    };
    BundleTestTool command(sizeof(argv) / sizeof(argv[0]), argv);
    SetMgrProxy(command);

    ErrCode result = command.RunAsGetLaunchServices();

    EXPECT_EQ(result, ERR_OK);
    EXPECT_TRUE(mgrHost_->called_);
    EXPECT_NE(command.resultReceiver_.find("getLaunchServices successfully"), std::string::npos);
    EXPECT_NE(command.resultReceiver_.find("type: daemon"), std::string::npos);
    EXPECT_NE(command.resultReceiver_.find("activeOnInstall: 0"), std::string::npos);
}

/**
 * @tc.number: Bundle_Test_Tool_Get_Launch_Services_0300
 * @tc.name: RunAsGetLaunchServices
 * @tc.desc: The command returns and prints the exact error reported by IBundleMgr.
 */
HWTEST_F(BundleTestToolGetLaunchServicesTest, Bundle_Test_Tool_Get_Launch_Services_0300,
    Function | MediumTest | TestSize.Level1)
{
    mgrHost_->result_ = ERR_APPEXECFWK_PARCEL_ERROR;

    char *argv[] = {
        const_cast<char *>("bundle_test_tool"),
        const_cast<char *>("getLaunchServices"),
        const_cast<char *>("-n"),
        const_cast<char *>(TEST_BUNDLE_NAME.c_str()),
        const_cast<char *>("-m"),
        const_cast<char *>(TEST_MODULE_NAME.c_str()),
        const_cast<char *>("-u"),
        const_cast<char *>("101"),
    };
    BundleTestTool command(sizeof(argv) / sizeof(argv[0]), argv);
    SetMgrProxy(command);

    ErrCode result = command.RunAsGetLaunchServices();

    EXPECT_EQ(result, ERR_APPEXECFWK_PARCEL_ERROR);
    EXPECT_TRUE(mgrHost_->called_);
    EXPECT_NE(command.resultReceiver_.find("getLaunchServices failed"), std::string::npos);
    EXPECT_NE(command.resultReceiver_.find(std::to_string(ERR_APPEXECFWK_PARCEL_ERROR)), std::string::npos);
}

/**
 * @tc.number: Bundle_Test_Tool_Get_Launch_Services_0400
 * @tc.name: RunAsGetLaunchServices
 * @tc.desc: An empty launch service list still reports success with developer
 *           identifiers printed and no service entries.
 */
HWTEST_F(BundleTestToolGetLaunchServicesTest, Bundle_Test_Tool_Get_Launch_Services_0400,
    Function | MediumTest | TestSize.Level1)
{
    mgrHost_->launchServicesResult_.developerId = TEST_DEVELOPER_ID;
    mgrHost_->launchServicesResult_.appIdentifier = TEST_APP_IDENTIFIER;

    char *argv[] = {
        const_cast<char *>("bundle_test_tool"),
        const_cast<char *>("getLaunchServices"),
        const_cast<char *>("-n"),
        const_cast<char *>(TEST_BUNDLE_NAME.c_str()),
        const_cast<char *>("-m"),
        const_cast<char *>(TEST_MODULE_NAME.c_str()),
        const_cast<char *>("-u"),
        const_cast<char *>("101"),
    };
    BundleTestTool command(sizeof(argv) / sizeof(argv[0]), argv);
    SetMgrProxy(command);

    ErrCode result = command.RunAsGetLaunchServices();

    EXPECT_EQ(result, ERR_OK);
    EXPECT_TRUE(mgrHost_->called_);
    EXPECT_NE(command.resultReceiver_.find("getLaunchServices successfully"), std::string::npos);
    EXPECT_NE(command.resultReceiver_.find("developerId: " + TEST_DEVELOPER_ID), std::string::npos);
    EXPECT_NE(command.resultReceiver_.find("launchServices:"), std::string::npos);
    EXPECT_EQ(command.resultReceiver_.find("name: " + TEST_SERVICE_NAME), std::string::npos);
}

/**
 * @tc.number: Bundle_Test_Tool_Get_Launch_Services_0500
 * @tc.name: RunAsGetLaunchServices
 * @tc.desc: Calling the command without any option prints the usage help without
 *           invoking IBundleMgr.
 */
HWTEST_F(BundleTestToolGetLaunchServicesTest, Bundle_Test_Tool_Get_Launch_Services_0500,
    Function | MediumTest | TestSize.Level1)
{
    char *argv[] = {
        const_cast<char *>("bundle_test_tool"),
        const_cast<char *>("getLaunchServices"),
    };
    BundleTestTool command(sizeof(argv) / sizeof(argv[0]), argv);
    SetMgrProxy(command);

    ErrCode result = command.RunAsGetLaunchServices();

    EXPECT_EQ(result, OHOS::ERR_INVALID_VALUE);
    EXPECT_FALSE(mgrHost_->called_);
    EXPECT_NE(command.resultReceiver_.find("usage: bundle_test_tool getLaunchServices"), std::string::npos);
}
}  // namespace OHOS
