//------------------------------------------------------------------------------
// kexconfigpage.cpp
//------------------------------------------------------------------------------
//
// This library is free software; you can redistribute it and/or
// modify it under the terms of the GNU Lesser General Public
// License as published by the Free Software Foundation; either
// version 2.1 of the License, or (at your option) any later version.
//
// This library is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
// Lesser General Public License for more details.
//
// You should have received a copy of the GNU Lesser General Public
// License along with this library; if not, write to the Free Software
// Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA
// 02110-1301  USA
//
//------------------------------------------------------------------------------
#include "kexconfigpage.h"

#include "datapaths.h"
#include "ini/ini.h"
#include "ini/inivariable.h"
#include "plugins/engineplugin.h"
#include "templatedpathresolver.h"

#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QStyle>
#include <QVBoxLayout>

KexConfigPage::KexConfigPage(EnginePlugin *plugin, IniSection &cfg, QWidget *parent)
	: EngineConfigPage(plugin, cfg, parent)
{
	QWidget *container = new QWidget(this);
	QVBoxLayout *layout = new QVBoxLayout(container);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->addWidget(new QLabel(tr("Game directory for menu/damo_config.js:"), container));

	QHBoxLayout *row = new QHBoxLayout();
	leGameDirectory = new QLineEdit(container);
	QPushButton *btnBrowse = new QPushButton(container);
	btnBrowse->setToolTip(tr("Browse"));
	btnBrowse->setIcon(style()->standardIcon(QStyle::SP_DirOpenIcon));
	row->addWidget(leGameDirectory);
	row->addWidget(btnBrowse);
	layout->addLayout(row);

	QLabel *hint = new QLabel(tr(
		"Directory that contains menu/. Only used to locate menu/damo_config.js; "
		"the game is still launched from the configured executable. "
		"Leave empty to use the executable's directory."), container);
	hint->setWordWrap(true);
	layout->addWidget(hint);

	addWidget(container);
	connect(btnBrowse, SIGNAL(clicked()), this, SLOT(browseGameDirectory()));
}

void KexConfigPage::browseGameDirectory()
{
	QString startDir;
	const QString current = leGameDirectory->text().trimmed();
	if (!current.isEmpty())
	{
		startDir = gDoomseekerTemplatedPathResolver().resolve(current);
	}
	const QString dir = QFileDialog::getExistingDirectory(this,
		tr("Doomseeker - choose DOOM + DOOM II game directory"), startDir);
	if (!dir.isEmpty())
	{
		leGameDirectory->setText(gDefaultDataPaths->portablizePath(dir));
	}
}

void KexConfigPage::readSettings()
{
	EngineConfigPage::readSettings();
	IniSection &config = *plugin()->data()->pConfig;
	leGameDirectory->setText(config.value("GameDirectory").toString());
}

void KexConfigPage::saveSettings()
{
	EngineConfigPage::saveSettings();
	IniSection &config = *plugin()->data()->pConfig;
	config["GameDirectory"] = leGameDirectory->text().trimmed();
}
