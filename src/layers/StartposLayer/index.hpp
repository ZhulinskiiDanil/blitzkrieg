#pragma once
#include <Geode/Geode.hpp>

#include "../../config.hpp"
#include "../../serialization/startpos/index.hpp"
#include "../../utils/encodeURIComponent.hpp"
#include "../../ui/RectNode.hpp"

namespace blitz
{
class BlitzStartPosLayer : public CCLayer,
											public SetIDPopupDelegate,
											public LevelManagerDelegate,
											public TableViewDataSource
{
public:
	static BlitzStartPosLayer *create();
	static CCScene *scene();
	~BlitzStartPosLayer();

protected:
	GJListLayer *m_levelList;
	CCMenu *m_searchBarMenu;
	TextInput *m_searchBar;
	CCLabelBMFont *m_levelsCountLabel;
	CCLabelBMFont *m_pageLabel;
	CCMenuItemSpriteExtra *m_pageButton;
	CCMenuItemSpriteExtra *m_backButton;
	CCMenuItemSpriteExtra *m_leftButton;
	CCMenuItemSpriteExtra *m_rightButton;
	InfoAlertButton *m_infoButton;
	CCMenuItemSpriteExtra *m_randomButton;
	CCMenuItemSpriteExtra *m_firstButton;
	CCMenuItemSpriteExtra *m_lastButton;
	LoadingCircle *m_loadingCircle;

	TaskHolder<web::WebResponse> m_listener;
	std::string m_query;
	size_t m_page = 1;
	size_t m_lvlsPerPage = 10;
	size_t m_totalLevels = 0;
	size_t m_totalPages = 0;
	std::vector<GJGameLevel *> m_levels;
	std::vector<StartPosLevel> m_searchResults;
	std::unordered_map<int, std::string> m_downloadUrls;

	std::string m_info = "Blitzkrieg as a tactic works best when used on a proper StartPos Copy (SP for short). However, the vast majority of them available on the servers is really not that great. But worry not, we have a solution! Just try playing on our copies, which are made by the best StartPos makers in Geometry Dash. SPs are strategically placed at the most important parts of the level, linking it all together beautifully. Moreover, each StartPos starts with a short auto part, so that you have enough time to focus and concentrate on every single attempt. Give it a try!";
	float m_levelCellHeigth = 90.0f;
	float m_customCellHeigth = 90.0f;
	std::string m_lastReqUrl;
	bool m_isLoading = false;

	bool init() override;
	void onExit() override;

	void onOpenDownloadLink(CCObject *sender);

	void reload();
	void page(size_t page);
	void search();
	void toggleLoading(bool isToggled);
	void loadStartPosLevelList(bool isRefresh = false);
	std::string generateRequestURL();

	void loadLevels();
	void loadLevelsFinished(CCArray *levels, char const *key) override;
	void loadLevelsFailed(char const *key, int p1) override;

	virtual int numberOfRowsInSection(unsigned int section, TableView *tableView) override;
	virtual unsigned int numberOfSectionsInTableView(TableView *tableView) override;
	virtual TableViewCell *cellForRowAtIndexPath(CCIndexPath &indexPath, TableView *tableView) override;
	void setIDPopupClosed(SetIDPopup *, int) override;
	void keyDown(cocos2d::enumKeyCodes, double d) override;
	void keyBackClicked() override;
};

} // namespace blitz
