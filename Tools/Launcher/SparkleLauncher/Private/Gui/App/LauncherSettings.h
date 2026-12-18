#pragma once

#include "RHI/Public/Diagnostics/ExternalCaptureProvider.h"

#include <QtCore/QObject>
#include <QtCore/QString>

namespace SparkleLauncher
{
	class LauncherSettings final : public QObject
	{
		Q_OBJECT

	public:
		explicit LauncherSettings(QObject* parent = nullptr);

		const QString& RunMode() const { return m_runMode; }

		const QString& BuildConfiguration() const { return m_buildConfiguration; }

		const QString& EditorProfile() const;
		const QString& GameProfile() const;

		const QString& GraphicsApi() const { return m_graphicsApi; }

		ExternalCaptureProvider CaptureProvider() const { return m_captureProvider; }

		bool IsGpuCrashDebuggingEnabled() const { return m_bGpuCrashDebuggingEnabled; }

		const QString& ShaderExportPath() const { return m_shaderExportPath; }

		const QString& GpuCrashInspectorPath() const { return m_gpuCrashInspectorPath; }



	public slots:
		void SetRunMode(const QString& runMode);
		void SetBuildConfiguration(const QString& configuration);
		void SetGraphicsApi(const QString& graphicsApi);
		void SetCaptureProvider(const QString& provider);
		void SetGpuCrashDebuggingEnabled(bool bEnabled);
		void SetShaderExportPath(const QString& path);
		void SetGpuCrashInspectorPath(const QString& path);

	signals:
		void SettingsChanged();

	private:
		template <typename TValue> void AssignSetting(TValue& setting, const TValue& value)
		{
			if (setting != value)
			{
				setting = value;
				emit SettingsChanged();
			}
		}

		QString m_runMode = "editor";

		QString m_buildConfiguration = "development";
		QString m_graphicsApi = "d3d12";
		ExternalCaptureProvider m_captureProvider = ExternalCaptureProvider::None;
		bool m_bGpuCrashDebuggingEnabled = false;
		QString m_shaderExportPath;
		QString m_gpuCrashInspectorPath;
	};
}
