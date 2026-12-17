//------------------------------------------------------------------------------
// kexconfigpage.h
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
#ifndef DOOMSEEKER_PLUGINS_KEX_KEXCONFIGPAGE_H
#define DOOMSEEKER_PLUGINS_KEX_KEXCONFIGPAGE_H

#include "gui/configuration/engineconfigpage.h"

class QLineEdit;

class KexConfigPage : public EngineConfigPage
{
	Q_OBJECT

public:
	KexConfigPage(EnginePlugin *plugin, IniSection &cfg, QWidget *parent = nullptr);

protected:
	void readSettings() override;
	void saveSettings() override;

private slots:
	void browseGameDirectory();

private:
	QLineEdit *leGameDirectory;
};

#endif
