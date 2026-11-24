#include "SageAppInfo.h"
#include "SageDefine.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "infra/db/SageDbConfig.h"
#include "infra/db/SageMallSalesRepository.h"
#include "infra/db/SageSchemaInitializer.h"
#include "infra/mall/SageCafe24AccessTokenSource.h"
#include "infra/mall/SageCafe24ConnectionChecker.h"
#include "infra/mall/SageCafe24MallSalesSource.h"
#include "infra/mall/SageCoupangConnectionChecker.h"
#include "infra/mall/SageCoupangMallSalesSource.h"
#include "infra/mall/SageDemoMallSalesSource.h"
#include "infra/mall/SageMallDataCheckLog.h"
#include "infra/mall/SageMallDefine.h"
#include "infra/mall/SageMallProbeReport.h"
#include "infra/mall/SageMallRequestLimiter.h"
#include "infra/mall/SageMallSalesSourceRouter.h"
#include "infra/mall/SageMallSettingsRepository.h"
#include "infra/mall/SageNaverConnectionChecker.h"
#include "infra/mall/SageNaverMallSalesSource.h"
#include "infra/mall/SageStoredMallSalesSource.h"
#include "ui/dashboard/SageDashboardController.h"
#include "ui/dialogs/SageMessageBoxDlg.h"
#include "ui/style/SageFontCatalog.h"
#include "ui/style/SageFontRegistry.h"
#include "ui/style/SageStyle.h"
#include "ui/window/SageMainWindow.h"

#include <QApplication>
#include <QCoreApplication>
#include <QDateTime>
#include <QIcon>
#include <QLoggingCategory>
#include <QString>
#include <QStyle>
#include <QThreadPool>

#include <cstdlib>
#include <functional>

Q_STATIC_LOGGING_CATEGORY(sageAppLog, SAGE_LOG_CATEGORY_APP)

static int failStartup(const QString& error)
{
    qCCritical(sageAppLog).noquote() << error;
    SageMessageBoxDlg errorDialog(SageMessageIcon::Error, error);
    errorDialog.exec();
    return EXIT_FAILURE;
}

int main(int argc, char* argv[])
{
    if (qstrlen(SAGE_QPA_PLATFORM_ARGUMENTS) > 0 && !qEnvironmentVariableIsSet(SAGE_QPA_PLATFORM_ENV)) {
        qputenv(SAGE_QPA_PLATFORM_ENV, SAGE_QPA_PLATFORM_ARGUMENTS);
    }
    QApplication application(argc, argv);
    QCoreApplication::setOrganizationName(SAGE_ORGANIZATION_NAME);
    QCoreApplication::setApplicationName(SAGE_APPLICATION_NAME);
    QCoreApplication::setApplicationVersion(SAGE_APPLICATION_VERSION);
    QApplication::setWindowIcon(QIcon(SAGE_APP_ICON_RESOURCE));

    QString error;
    if (!SageFontRegistry::registerApplicationFonts(error)) {
        qCWarning(sageAppLog).noquote() << error;
    }
    QApplication::setStyle(new SageStyle);
    QApplication::setPalette(QApplication::style()->standardPalette());
    QApplication::setFont(SageFontCatalog::font(SageFontRole::Body));

    SageDbConfig dbConfig;
    if (!SageDbConfig::buildDefaultConfig(dbConfig, error) || !SageSchemaInitializer(dbConfig).prepare(error)) {
        return failStartup(error);
    }

    QString mallSettingsPath;
    if (!SageMallSettingsRepository::buildDefaultFilePath(mallSettingsPath, error)) {
        return failStartup(error);
    }
    const SageMallSettingsRepository mallSettingsRepository(mallSettingsPath);
    if (!mallSettingsRepository.writeExampleFileIfMissing(error)) {
        qCWarning(sageAppLog).noquote() << error;
    }
    SageMallRequestLimiter mallRequestLimiter(SAGE_MALL_REQUEST_INTERVALS_MS, SAGE_MALL_ERROR_HOLD_RULES);
    SageMallRequestLimiter rocketGrowthRequestLimiter(SAGE_COUPANG_RG_REQUEST_INTERVALS_MS, SAGE_MALL_ERROR_HOLD_RULES);
    const std::function<QDateTime()> currentDateTime = currentKstDateTime;
    QString mallDataCheckDirectory;
    if (!SageMallDataCheckLog::buildDefaultDirectory(mallDataCheckDirectory, error)) {
        qCWarning(sageAppLog).noquote() << error;
    }
    const SageMallDataCheckLog mallDataCheckLog(mallDataCheckDirectory);
    const SageMallSalesRepository mallSalesRepository(dbConfig);
    const SageDemoMallSalesSource demoMallSalesSource(mallSettingsRepository, currentDateTime);
    const SageNaverMallSalesSource naverMallSalesSource(SAGE_NAVER_API_HOST, mallRequestLimiter, mallSettingsRepository,
                                                        mallDataCheckLog);
    const SageStoredMallSalesSource naverStoredMallSalesSource(naverMallSalesSource, mallSalesRepository,
                                                               currentDateTime);
    const SageCoupangMallSalesSource coupangMallSalesSource(SAGE_COUPANG_API_HOST, mallRequestLimiter,
                                                            rocketGrowthRequestLimiter, mallSettingsRepository,
                                                            mallDataCheckLog);
    const SageStoredMallSalesSource coupangStoredMallSalesSource(coupangMallSalesSource, mallSalesRepository,
                                                                 currentDateTime);
    const SageCafe24AccessTokenSource cafe24AccessTokenSource(SageCafe24ConnectionChecker::apiUrl, mallRequestLimiter,
                                                              mallSettingsRepository);
    const SageCafe24MallSalesSource cafe24MallSalesSource(
        SageCafe24ConnectionChecker::apiUrl, SageCafe24MallSalesSource::analyticsApiUrl, mallRequestLimiter,
        cafe24AccessTokenSource, mallSettingsRepository, mallDataCheckLog);
    const SageStoredMallSalesSource cafe24StoredMallSalesSource(cafe24MallSalesSource, mallSalesRepository,
                                                                currentDateTime);
    const SageMallSalesSourceRouter mallSalesSource(demoMallSalesSource,
                                                    {{SageMall::Naver, &naverStoredMallSalesSource},
                                                     {SageMall::Coupang, &coupangStoredMallSalesSource},
                                                     {SageMall::Cafe24, &cafe24StoredMallSalesSource}},
                                                    mallSettingsRepository);
    QThreadPool mallRequestPool;
    mallRequestPool.setMaxThreadCount(
        static_cast<int>(SAGE_MALLS.size()) + SAGE_MALL_REQUEST_POOL_CONNECTION_CHECK_THREADS +
        SAGE_MALL_REQUEST_POOL_SALES_BASIS_SAVE_THREADS + SAGE_MALL_REQUEST_POOL_ORDER_PLACE_RELOAD_THREADS);
    SageDashboardController dashboardController(mallSalesSource, mallSettingsRepository, mallSalesRepository,
                                                mallRequestPool);

    QString mallProbeDirectory;
    if (!SageMallProbeReport::buildDefaultDirectory(mallProbeDirectory, error)) {
        qCWarning(sageAppLog).noquote() << error;
    }
    const SageNaverConnectionChecker naverConnectionChecker(SAGE_NAVER_API_HOST, mallProbeDirectory, mallRequestLimiter,
                                                            mallSettingsRepository);
    const SageCoupangConnectionChecker coupangConnectionChecker(SAGE_COUPANG_API_HOST, mallProbeDirectory,
                                                                mallRequestLimiter, rocketGrowthRequestLimiter,
                                                                mallSettingsRepository);
    const SageCafe24ConnectionChecker cafe24ConnectionChecker(
        SageCafe24ConnectionChecker::apiUrl, SageCafe24MallSalesSource::analyticsApiUrl, mallProbeDirectory,
        mallRequestLimiter, cafe24AccessTokenSource, mallSettingsRepository);
    SageMainWindow mainWindow(dashboardController, mallRequestPool,
                              {&naverConnectionChecker, &coupangConnectionChecker, &cafe24ConnectionChecker});
    mainWindow.show();
    mainWindow.fitToAvailableScreen();
    const int exitCode = QApplication::exec();

    dashboardController.cancelRequests();
    mallRequestPool.waitForDone();
    return exitCode;
}
