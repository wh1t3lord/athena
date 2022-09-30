
// Generated from css3.g4 by ANTLR 4.7.2

#include "../include/css3Listener.h"

#include "../include/css3Parser.h"

using namespace antlrcpp;
using namespace antlr4;

css3Parser::css3Parser(TokenStream* input) : Parser(input)
{
	_interpreter = new atn::ParserATNSimulator(
		this, _atn, _decisionToDFA, _sharedContextCache);
}

css3Parser::~css3Parser()
{
	delete _interpreter;
}

std::string css3Parser::getGrammarFileName() const
{
	return "css3.g4";
}

const std::vector<std::string>& css3Parser::getRuleNames() const
{
	return _ruleNames;
}

dfa::Vocabulary& css3Parser::getVocabulary() const
{
	return _vocabulary;
}

//----------------- StylesheetContext
//------------------------------------------------------------------

css3Parser::StylesheetContext::StylesheetContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

css3Parser::WsContext* css3Parser::StylesheetContext::ws()
{
	return getRuleContext<css3Parser::WsContext>(0);
}

tree::TerminalNode* css3Parser::StylesheetContext::EOF()
{
	return getToken(css3Parser::EOF, 0);
}

std::vector<css3Parser::CharsetContext*>
css3Parser::StylesheetContext::charset()
{
	return getRuleContexts<css3Parser::CharsetContext>();
}

css3Parser::CharsetContext* css3Parser::StylesheetContext::charset(size_t i)
{
	return getRuleContext<css3Parser::CharsetContext>(i);
}

std::vector<css3Parser::ImportsContext*>
css3Parser::StylesheetContext::imports()
{
	return getRuleContexts<css3Parser::ImportsContext>();
}

css3Parser::ImportsContext* css3Parser::StylesheetContext::imports(size_t i)
{
	return getRuleContext<css3Parser::ImportsContext>(i);
}

std::vector<css3Parser::Namespace_Context*>
css3Parser::StylesheetContext::namespace_()
{
	return getRuleContexts<css3Parser::Namespace_Context>();
}

css3Parser::Namespace_Context* css3Parser::StylesheetContext::namespace_(
	size_t i)
{
	return getRuleContext<css3Parser::Namespace_Context>(i);
}

std::vector<css3Parser::NestedStatementContext*>
css3Parser::StylesheetContext::nestedStatement()
{
	return getRuleContexts<css3Parser::NestedStatementContext>();
}

css3Parser::NestedStatementContext*
css3Parser::StylesheetContext::nestedStatement(size_t i)
{
	return getRuleContext<css3Parser::NestedStatementContext>(i);
}

std::vector<tree::TerminalNode*> css3Parser::StylesheetContext::Comment()
{
	return getTokens(css3Parser::Comment);
}

tree::TerminalNode* css3Parser::StylesheetContext::Comment(size_t i)
{
	return getToken(css3Parser::Comment, i);
}

std::vector<tree::TerminalNode*> css3Parser::StylesheetContext::Space()
{
	return getTokens(css3Parser::Space);
}

tree::TerminalNode* css3Parser::StylesheetContext::Space(size_t i)
{
	return getToken(css3Parser::Space, i);
}

std::vector<tree::TerminalNode*> css3Parser::StylesheetContext::Cdo()
{
	return getTokens(css3Parser::Cdo);
}

tree::TerminalNode* css3Parser::StylesheetContext::Cdo(size_t i)
{
	return getToken(css3Parser::Cdo, i);
}

std::vector<tree::TerminalNode*> css3Parser::StylesheetContext::Cdc()
{
	return getTokens(css3Parser::Cdc);
}

tree::TerminalNode* css3Parser::StylesheetContext::Cdc(size_t i)
{
	return getToken(css3Parser::Cdc, i);
}

size_t css3Parser::StylesheetContext::getRuleIndex() const
{
	return css3Parser::RuleStylesheet;
}

void css3Parser::StylesheetContext::enterRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterStylesheet(this);
}

void css3Parser::StylesheetContext::exitRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitStylesheet(this);
}

css3Parser::StylesheetContext* css3Parser::stylesheet()
{
	StylesheetContext* _localctx =
		_tracker.createInstance<StylesheetContext>(_ctx, getState());
	enterRule(_localctx, 0, css3Parser::RuleStylesheet);
	size_t _la = 0;

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(158);
		ws();
		setState(168);
		_errHandler->sync(this);
		_la = _input->LA(1);
		while (_la == css3Parser::Charset)
		{
			setState(159);
			charset();
			setState(163);
			_errHandler->sync(this);
			_la = _input->LA(1);
			while ((((_la & ~0x3fULL) == 0) &&
				((1ULL << _la) &
					((1ULL << css3Parser::Comment) |
						(1ULL << css3Parser::Space) |
						(1ULL << css3Parser::Cdo) |
						(1ULL << css3Parser::Cdc))) != 0))
			{
				setState(160);
				_la = _input->LA(1);
				if (!((((_la & ~0x3fULL) == 0) &&
						((1ULL << _la) &
							((1ULL << css3Parser::Comment) |
								(1ULL << css3Parser::Space) |
								(1ULL << css3Parser::Cdo) |
								(1ULL << css3Parser::Cdc))) != 0)))
				{
					_errHandler->recoverInline(this);
				}
				else
				{
					_errHandler->reportMatch(this);
					consume();
				}
				setState(165);
				_errHandler->sync(this);
				_la = _input->LA(1);
			}
			setState(170);
			_errHandler->sync(this);
			_la = _input->LA(1);
		}
		setState(180);
		_errHandler->sync(this);
		_la = _input->LA(1);
		while (_la == css3Parser::Import)
		{
			setState(171);
			imports();
			setState(175);
			_errHandler->sync(this);
			_la = _input->LA(1);
			while ((((_la & ~0x3fULL) == 0) &&
				((1ULL << _la) &
					((1ULL << css3Parser::Comment) |
						(1ULL << css3Parser::Space) |
						(1ULL << css3Parser::Cdo) |
						(1ULL << css3Parser::Cdc))) != 0))
			{
				setState(172);
				_la = _input->LA(1);
				if (!((((_la & ~0x3fULL) == 0) &&
						((1ULL << _la) &
							((1ULL << css3Parser::Comment) |
								(1ULL << css3Parser::Space) |
								(1ULL << css3Parser::Cdo) |
								(1ULL << css3Parser::Cdc))) != 0)))
				{
					_errHandler->recoverInline(this);
				}
				else
				{
					_errHandler->reportMatch(this);
					consume();
				}
				setState(177);
				_errHandler->sync(this);
				_la = _input->LA(1);
			}
			setState(182);
			_errHandler->sync(this);
			_la = _input->LA(1);
		}
		setState(192);
		_errHandler->sync(this);
		_la = _input->LA(1);
		while (_la == css3Parser::Namespace)
		{
			setState(183);
			namespace_();
			setState(187);
			_errHandler->sync(this);
			_la = _input->LA(1);
			while ((((_la & ~0x3fULL) == 0) &&
				((1ULL << _la) &
					((1ULL << css3Parser::Comment) |
						(1ULL << css3Parser::Space) |
						(1ULL << css3Parser::Cdo) |
						(1ULL << css3Parser::Cdc))) != 0))
			{
				setState(184);
				_la = _input->LA(1);
				if (!((((_la & ~0x3fULL) == 0) &&
						((1ULL << _la) &
							((1ULL << css3Parser::Comment) |
								(1ULL << css3Parser::Space) |
								(1ULL << css3Parser::Cdo) |
								(1ULL << css3Parser::Cdc))) != 0)))
				{
					_errHandler->recoverInline(this);
				}
				else
				{
					_errHandler->reportMatch(this);
					consume();
				}
				setState(189);
				_errHandler->sync(this);
				_la = _input->LA(1);
			}
			setState(194);
			_errHandler->sync(this);
			_la = _input->LA(1);
		}
		setState(204);
		_errHandler->sync(this);
		_la = _input->LA(1);
		while ((((_la & ~0x3fULL) == 0) &&
			((1ULL << _la) &
				((1ULL << css3Parser::T__1) | (1ULL << css3Parser::T__2) |
					(1ULL << css3Parser::T__4) | (1ULL << css3Parser::T__6) |
					(1ULL << css3Parser::T__7) | (1ULL << css3Parser::T__8) |
					(1ULL << css3Parser::T__9) | (1ULL << css3Parser::T__14) |
					(1ULL << css3Parser::Includes) |
					(1ULL << css3Parser::DashMatch) |
					(1ULL << css3Parser::Hash) | (1ULL << css3Parser::Page) |
					(1ULL << css3Parser::Media) |
					(1ULL << css3Parser::Percentage) |
					(1ULL << css3Parser::Uri) |
					(1ULL << css3Parser::UnicodeRange) |
					(1ULL << css3Parser::MediaOnly) |
					(1ULL << css3Parser::Not) | (1ULL << css3Parser::And) |
					(1ULL << css3Parser::Dimension) |
					(1ULL << css3Parser::UnknownDimension) |
					(1ULL << css3Parser::Plus) | (1ULL << css3Parser::Minus) |
					(1ULL << css3Parser::PseudoNot) |
					(1ULL << css3Parser::Number) |
					(1ULL << css3Parser::String_) |
					(1ULL << css3Parser::FontFace) |
					(1ULL << css3Parser::Supports) | (1ULL << css3Parser::Or) |
					(1ULL << css3Parser::Keyframes) |
					(1ULL << css3Parser::From) | (1ULL << css3Parser::To) |
					(1ULL << css3Parser::Viewport) |
					(1ULL << css3Parser::CounterStyle) |
					(1ULL << css3Parser::FontFeatureValues) |
					(1ULL << css3Parser::Ident) |
					(1ULL << css3Parser::Function_))) != 0))
		{
			setState(195);
			nestedStatement();
			setState(199);
			_errHandler->sync(this);
			_la = _input->LA(1);
			while ((((_la & ~0x3fULL) == 0) &&
				((1ULL << _la) &
					((1ULL << css3Parser::Comment) |
						(1ULL << css3Parser::Space) |
						(1ULL << css3Parser::Cdo) |
						(1ULL << css3Parser::Cdc))) != 0))
			{
				setState(196);
				_la = _input->LA(1);
				if (!((((_la & ~0x3fULL) == 0) &&
						((1ULL << _la) &
							((1ULL << css3Parser::Comment) |
								(1ULL << css3Parser::Space) |
								(1ULL << css3Parser::Cdo) |
								(1ULL << css3Parser::Cdc))) != 0)))
				{
					_errHandler->recoverInline(this);
				}
				else
				{
					_errHandler->reportMatch(this);
					consume();
				}
				setState(201);
				_errHandler->sync(this);
				_la = _input->LA(1);
			}
			setState(206);
			_errHandler->sync(this);
			_la = _input->LA(1);
		}
		setState(207);
		match(css3Parser::EOF);
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- CharsetContext
//------------------------------------------------------------------

css3Parser::CharsetContext::CharsetContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

size_t css3Parser::CharsetContext::getRuleIndex() const
{
	return css3Parser::RuleCharset;
}

void css3Parser::CharsetContext::copyFrom(CharsetContext* ctx)
{
	ParserRuleContext::copyFrom(ctx);
}

//----------------- BadCharsetContext
//------------------------------------------------------------------

tree::TerminalNode* css3Parser::BadCharsetContext::Charset()
{
	return getToken(css3Parser::Charset, 0);
}

std::vector<css3Parser::WsContext*> css3Parser::BadCharsetContext::ws()
{
	return getRuleContexts<css3Parser::WsContext>();
}

css3Parser::WsContext* css3Parser::BadCharsetContext::ws(size_t i)
{
	return getRuleContext<css3Parser::WsContext>(i);
}

tree::TerminalNode* css3Parser::BadCharsetContext::String_()
{
	return getToken(css3Parser::String_, 0);
}

css3Parser::BadCharsetContext::BadCharsetContext(CharsetContext* ctx)
{
	copyFrom(ctx);
}

void css3Parser::BadCharsetContext::enterRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterBadCharset(this);
}
void css3Parser::BadCharsetContext::exitRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitBadCharset(this);
}
//----------------- GoodCharsetContext
//------------------------------------------------------------------

tree::TerminalNode* css3Parser::GoodCharsetContext::Charset()
{
	return getToken(css3Parser::Charset, 0);
}

std::vector<css3Parser::WsContext*> css3Parser::GoodCharsetContext::ws()
{
	return getRuleContexts<css3Parser::WsContext>();
}

css3Parser::WsContext* css3Parser::GoodCharsetContext::ws(size_t i)
{
	return getRuleContext<css3Parser::WsContext>(i);
}

tree::TerminalNode* css3Parser::GoodCharsetContext::String_()
{
	return getToken(css3Parser::String_, 0);
}

css3Parser::GoodCharsetContext::GoodCharsetContext(CharsetContext* ctx)
{
	copyFrom(ctx);
}

void css3Parser::GoodCharsetContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterGoodCharset(this);
}
void css3Parser::GoodCharsetContext::exitRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitGoodCharset(this);
}
css3Parser::CharsetContext* css3Parser::charset()
{
	CharsetContext* _localctx =
		_tracker.createInstance<CharsetContext>(_ctx, getState());
	enterRule(_localctx, 2, css3Parser::RuleCharset);

	auto onExit = finally([=] { exitRule(); });
	try
	{
		setState(221);
		_errHandler->sync(this);
		switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
			_input, 8, _ctx))
		{
		case 1:
		{
			_localctx = dynamic_cast<CharsetContext*>(
				_tracker.createInstance<css3Parser::GoodCharsetContext>(
					_localctx));
			enterOuterAlt(_localctx, 1);
			setState(209);
			match(css3Parser::Charset);
			setState(210);
			ws();
			setState(211);
			match(css3Parser::String_);
			setState(212);
			ws();
			setState(213);
			match(css3Parser::T__0);
			setState(214);
			ws();
			break;
		}

		case 2:
		{
			_localctx = dynamic_cast<CharsetContext*>(
				_tracker.createInstance<css3Parser::BadCharsetContext>(
					_localctx));
			enterOuterAlt(_localctx, 2);
			setState(216);
			match(css3Parser::Charset);
			setState(217);
			ws();
			setState(218);
			match(css3Parser::String_);
			setState(219);
			ws();
			break;
		}
		}
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- ImportsContext
//------------------------------------------------------------------

css3Parser::ImportsContext::ImportsContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

size_t css3Parser::ImportsContext::getRuleIndex() const
{
	return css3Parser::RuleImports;
}

void css3Parser::ImportsContext::copyFrom(ImportsContext* ctx)
{
	ParserRuleContext::copyFrom(ctx);
}

//----------------- BadImportContext
//------------------------------------------------------------------

tree::TerminalNode* css3Parser::BadImportContext::Import()
{
	return getToken(css3Parser::Import, 0);
}

std::vector<css3Parser::WsContext*> css3Parser::BadImportContext::ws()
{
	return getRuleContexts<css3Parser::WsContext>();
}

css3Parser::WsContext* css3Parser::BadImportContext::ws(size_t i)
{
	return getRuleContext<css3Parser::WsContext>(i);
}

css3Parser::MediaQueryListContext*
css3Parser::BadImportContext::mediaQueryList()
{
	return getRuleContext<css3Parser::MediaQueryListContext>(0);
}

tree::TerminalNode* css3Parser::BadImportContext::String_()
{
	return getToken(css3Parser::String_, 0);
}

tree::TerminalNode* css3Parser::BadImportContext::Uri()
{
	return getToken(css3Parser::Uri, 0);
}

css3Parser::BadImportContext::BadImportContext(ImportsContext* ctx)
{
	copyFrom(ctx);
}

void css3Parser::BadImportContext::enterRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterBadImport(this);
}
void css3Parser::BadImportContext::exitRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitBadImport(this);
}
//----------------- GoodImportContext
//------------------------------------------------------------------

tree::TerminalNode* css3Parser::GoodImportContext::Import()
{
	return getToken(css3Parser::Import, 0);
}

std::vector<css3Parser::WsContext*> css3Parser::GoodImportContext::ws()
{
	return getRuleContexts<css3Parser::WsContext>();
}

css3Parser::WsContext* css3Parser::GoodImportContext::ws(size_t i)
{
	return getRuleContext<css3Parser::WsContext>(i);
}

css3Parser::MediaQueryListContext*
css3Parser::GoodImportContext::mediaQueryList()
{
	return getRuleContext<css3Parser::MediaQueryListContext>(0);
}

tree::TerminalNode* css3Parser::GoodImportContext::String_()
{
	return getToken(css3Parser::String_, 0);
}

tree::TerminalNode* css3Parser::GoodImportContext::Uri()
{
	return getToken(css3Parser::Uri, 0);
}

css3Parser::GoodImportContext::GoodImportContext(ImportsContext* ctx)
{
	copyFrom(ctx);
}

void css3Parser::GoodImportContext::enterRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterGoodImport(this);
}
void css3Parser::GoodImportContext::exitRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitGoodImport(this);
}
css3Parser::ImportsContext* css3Parser::imports()
{
	ImportsContext* _localctx =
		_tracker.createInstance<ImportsContext>(_ctx, getState());
	enterRule(_localctx, 4, css3Parser::RuleImports);
	size_t _la = 0;

	auto onExit = finally([=] { exitRule(); });
	try
	{
		setState(249);
		_errHandler->sync(this);
		switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
			_input, 9, _ctx))
		{
		case 1:
		{
			_localctx = dynamic_cast<ImportsContext*>(
				_tracker.createInstance<css3Parser::GoodImportContext>(
					_localctx));
			enterOuterAlt(_localctx, 1);
			setState(223);
			match(css3Parser::Import);
			setState(224);
			ws();
			setState(225);
			_la = _input->LA(1);
			if (!(_la == css3Parser::Uri

					|| _la == css3Parser::String_))
			{
				_errHandler->recoverInline(this);
			}
			else
			{
				_errHandler->reportMatch(this);
				consume();
			}
			setState(226);
			ws();
			setState(227);
			mediaQueryList();
			setState(228);
			match(css3Parser::T__0);
			setState(229);
			ws();
			break;
		}

		case 2:
		{
			_localctx = dynamic_cast<ImportsContext*>(
				_tracker.createInstance<css3Parser::GoodImportContext>(
					_localctx));
			enterOuterAlt(_localctx, 2);
			setState(231);
			match(css3Parser::Import);
			setState(232);
			ws();
			setState(233);
			_la = _input->LA(1);
			if (!(_la == css3Parser::Uri

					|| _la == css3Parser::String_))
			{
				_errHandler->recoverInline(this);
			}
			else
			{
				_errHandler->reportMatch(this);
				consume();
			}
			setState(234);
			ws();
			setState(235);
			match(css3Parser::T__0);
			setState(236);
			ws();
			break;
		}

		case 3:
		{
			_localctx = dynamic_cast<ImportsContext*>(
				_tracker.createInstance<css3Parser::BadImportContext>(
					_localctx));
			enterOuterAlt(_localctx, 3);
			setState(238);
			match(css3Parser::Import);
			setState(239);
			ws();
			setState(240);
			_la = _input->LA(1);
			if (!(_la == css3Parser::Uri

					|| _la == css3Parser::String_))
			{
				_errHandler->recoverInline(this);
			}
			else
			{
				_errHandler->reportMatch(this);
				consume();
			}
			setState(241);
			ws();
			setState(242);
			mediaQueryList();
			break;
		}

		case 4:
		{
			_localctx = dynamic_cast<ImportsContext*>(
				_tracker.createInstance<css3Parser::BadImportContext>(
					_localctx));
			enterOuterAlt(_localctx, 4);
			setState(244);
			match(css3Parser::Import);
			setState(245);
			ws();
			setState(246);
			_la = _input->LA(1);
			if (!(_la == css3Parser::Uri

					|| _la == css3Parser::String_))
			{
				_errHandler->recoverInline(this);
			}
			else
			{
				_errHandler->reportMatch(this);
				consume();
			}
			setState(247);
			ws();
			break;
		}
		}
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- Namespace_Context
//------------------------------------------------------------------

css3Parser::Namespace_Context::Namespace_Context(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

size_t css3Parser::Namespace_Context::getRuleIndex() const
{
	return css3Parser::RuleNamespace_;
}

void css3Parser::Namespace_Context::copyFrom(Namespace_Context* ctx)
{
	ParserRuleContext::copyFrom(ctx);
}

//----------------- GoodNamespaceContext
//------------------------------------------------------------------

tree::TerminalNode* css3Parser::GoodNamespaceContext::Namespace()
{
	return getToken(css3Parser::Namespace, 0);
}

std::vector<css3Parser::WsContext*> css3Parser::GoodNamespaceContext::ws()
{
	return getRuleContexts<css3Parser::WsContext>();
}

css3Parser::WsContext* css3Parser::GoodNamespaceContext::ws(size_t i)
{
	return getRuleContext<css3Parser::WsContext>(i);
}

tree::TerminalNode* css3Parser::GoodNamespaceContext::String_()
{
	return getToken(css3Parser::String_, 0);
}

tree::TerminalNode* css3Parser::GoodNamespaceContext::Uri()
{
	return getToken(css3Parser::Uri, 0);
}

css3Parser::NamespacePrefixContext*
css3Parser::GoodNamespaceContext::namespacePrefix()
{
	return getRuleContext<css3Parser::NamespacePrefixContext>(0);
}

css3Parser::GoodNamespaceContext::GoodNamespaceContext(Namespace_Context* ctx)
{
	copyFrom(ctx);
}

void css3Parser::GoodNamespaceContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterGoodNamespace(this);
}
void css3Parser::GoodNamespaceContext::exitRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitGoodNamespace(this);
}
//----------------- BadNamespaceContext
//------------------------------------------------------------------

tree::TerminalNode* css3Parser::BadNamespaceContext::Namespace()
{
	return getToken(css3Parser::Namespace, 0);
}

std::vector<css3Parser::WsContext*> css3Parser::BadNamespaceContext::ws()
{
	return getRuleContexts<css3Parser::WsContext>();
}

css3Parser::WsContext* css3Parser::BadNamespaceContext::ws(size_t i)
{
	return getRuleContext<css3Parser::WsContext>(i);
}

tree::TerminalNode* css3Parser::BadNamespaceContext::String_()
{
	return getToken(css3Parser::String_, 0);
}

tree::TerminalNode* css3Parser::BadNamespaceContext::Uri()
{
	return getToken(css3Parser::Uri, 0);
}

css3Parser::NamespacePrefixContext*
css3Parser::BadNamespaceContext::namespacePrefix()
{
	return getRuleContext<css3Parser::NamespacePrefixContext>(0);
}

css3Parser::BadNamespaceContext::BadNamespaceContext(Namespace_Context* ctx)
{
	copyFrom(ctx);
}

void css3Parser::BadNamespaceContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterBadNamespace(this);
}
void css3Parser::BadNamespaceContext::exitRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitBadNamespace(this);
}
css3Parser::Namespace_Context* css3Parser::namespace_()
{
	Namespace_Context* _localctx =
		_tracker.createInstance<Namespace_Context>(_ctx, getState());
	enterRule(_localctx, 6, css3Parser::RuleNamespace_);
	size_t _la = 0;

	auto onExit = finally([=] { exitRule(); });
	try
	{
		setState(273);
		_errHandler->sync(this);
		switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
			_input, 12, _ctx))
		{
		case 1:
		{
			_localctx = dynamic_cast<Namespace_Context*>(
				_tracker.createInstance<css3Parser::GoodNamespaceContext>(
					_localctx));
			enterOuterAlt(_localctx, 1);
			setState(251);
			match(css3Parser::Namespace);
			setState(252);
			ws();
			setState(256);
			_errHandler->sync(this);

			_la = _input->LA(1);
			if ((((_la & ~0x3fULL) == 0) &&
					((1ULL << _la) &
						((1ULL << css3Parser::MediaOnly) |
							(1ULL << css3Parser::Not) |
							(1ULL << css3Parser::And) |
							(1ULL << css3Parser::Or) |
							(1ULL << css3Parser::From) |
							(1ULL << css3Parser::To) |
							(1ULL << css3Parser::Ident))) != 0))
			{
				setState(253);
				namespacePrefix();
				setState(254);
				ws();
			}
			setState(258);
			_la = _input->LA(1);
			if (!(_la == css3Parser::Uri

					|| _la == css3Parser::String_))
			{
				_errHandler->recoverInline(this);
			}
			else
			{
				_errHandler->reportMatch(this);
				consume();
			}
			setState(259);
			ws();
			setState(260);
			match(css3Parser::T__0);
			setState(261);
			ws();
			break;
		}

		case 2:
		{
			_localctx = dynamic_cast<Namespace_Context*>(
				_tracker.createInstance<css3Parser::BadNamespaceContext>(
					_localctx));
			enterOuterAlt(_localctx, 2);
			setState(263);
			match(css3Parser::Namespace);
			setState(264);
			ws();
			setState(268);
			_errHandler->sync(this);

			_la = _input->LA(1);
			if ((((_la & ~0x3fULL) == 0) &&
					((1ULL << _la) &
						((1ULL << css3Parser::MediaOnly) |
							(1ULL << css3Parser::Not) |
							(1ULL << css3Parser::And) |
							(1ULL << css3Parser::Or) |
							(1ULL << css3Parser::From) |
							(1ULL << css3Parser::To) |
							(1ULL << css3Parser::Ident))) != 0))
			{
				setState(265);
				namespacePrefix();
				setState(266);
				ws();
			}
			setState(270);
			_la = _input->LA(1);
			if (!(_la == css3Parser::Uri

					|| _la == css3Parser::String_))
			{
				_errHandler->recoverInline(this);
			}
			else
			{
				_errHandler->reportMatch(this);
				consume();
			}
			setState(271);
			ws();
			break;
		}
		}
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- NamespacePrefixContext
//------------------------------------------------------------------

css3Parser::NamespacePrefixContext::NamespacePrefixContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

css3Parser::IdentContext* css3Parser::NamespacePrefixContext::ident()
{
	return getRuleContext<css3Parser::IdentContext>(0);
}

size_t css3Parser::NamespacePrefixContext::getRuleIndex() const
{
	return css3Parser::RuleNamespacePrefix;
}

void css3Parser::NamespacePrefixContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterNamespacePrefix(this);
}

void css3Parser::NamespacePrefixContext::exitRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitNamespacePrefix(this);
}

css3Parser::NamespacePrefixContext* css3Parser::namespacePrefix()
{
	NamespacePrefixContext* _localctx =
		_tracker.createInstance<NamespacePrefixContext>(_ctx, getState());
	enterRule(_localctx, 8, css3Parser::RuleNamespacePrefix);

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(275);
		ident();
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- MediaContext
//------------------------------------------------------------------

css3Parser::MediaContext::MediaContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

tree::TerminalNode* css3Parser::MediaContext::Media()
{
	return getToken(css3Parser::Media, 0);
}

std::vector<css3Parser::WsContext*> css3Parser::MediaContext::ws()
{
	return getRuleContexts<css3Parser::WsContext>();
}

css3Parser::WsContext* css3Parser::MediaContext::ws(size_t i)
{
	return getRuleContext<css3Parser::WsContext>(i);
}

css3Parser::MediaQueryListContext* css3Parser::MediaContext::mediaQueryList()
{
	return getRuleContext<css3Parser::MediaQueryListContext>(0);
}

css3Parser::GroupRuleBodyContext* css3Parser::MediaContext::groupRuleBody()
{
	return getRuleContext<css3Parser::GroupRuleBodyContext>(0);
}

size_t css3Parser::MediaContext::getRuleIndex() const
{
	return css3Parser::RuleMedia;
}

void css3Parser::MediaContext::enterRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterMedia(this);
}

void css3Parser::MediaContext::exitRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitMedia(this);
}

css3Parser::MediaContext* css3Parser::media()
{
	MediaContext* _localctx =
		_tracker.createInstance<MediaContext>(_ctx, getState());
	enterRule(_localctx, 10, css3Parser::RuleMedia);

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(277);
		match(css3Parser::Media);
		setState(278);
		ws();
		setState(279);
		mediaQueryList();
		setState(280);
		groupRuleBody();
		setState(281);
		ws();
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- MediaQueryListContext
//------------------------------------------------------------------

css3Parser::MediaQueryListContext::MediaQueryListContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

std::vector<css3Parser::WsContext*> css3Parser::MediaQueryListContext::ws()
{
	return getRuleContexts<css3Parser::WsContext>();
}

css3Parser::WsContext* css3Parser::MediaQueryListContext::ws(size_t i)
{
	return getRuleContext<css3Parser::WsContext>(i);
}

std::vector<css3Parser::MediaQueryContext*>
css3Parser::MediaQueryListContext::mediaQuery()
{
	return getRuleContexts<css3Parser::MediaQueryContext>();
}

css3Parser::MediaQueryContext* css3Parser::MediaQueryListContext::mediaQuery(
	size_t i)
{
	return getRuleContext<css3Parser::MediaQueryContext>(i);
}

std::vector<tree::TerminalNode*> css3Parser::MediaQueryListContext::Comma()
{
	return getTokens(css3Parser::Comma);
}

tree::TerminalNode* css3Parser::MediaQueryListContext::Comma(size_t i)
{
	return getToken(css3Parser::Comma, i);
}

size_t css3Parser::MediaQueryListContext::getRuleIndex() const
{
	return css3Parser::RuleMediaQueryList;
}

void css3Parser::MediaQueryListContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterMediaQueryList(this);
}

void css3Parser::MediaQueryListContext::exitRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitMediaQueryList(this);
}

css3Parser::MediaQueryListContext* css3Parser::mediaQueryList()
{
	MediaQueryListContext* _localctx =
		_tracker.createInstance<MediaQueryListContext>(_ctx, getState());
	enterRule(_localctx, 12, css3Parser::RuleMediaQueryList);
	size_t _la = 0;

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(293);
		_errHandler->sync(this);

		switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
			_input, 14, _ctx))
		{
		case 1:
		{
			setState(283);
			mediaQuery();
			setState(290);
			_errHandler->sync(this);
			_la = _input->LA(1);
			while (_la == css3Parser::Comma)
			{
				setState(284);
				match(css3Parser::Comma);
				setState(285);
				ws();
				setState(286);
				mediaQuery();
				setState(292);
				_errHandler->sync(this);
				_la = _input->LA(1);
			}
			break;
		}
		}
		setState(295);
		ws();
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- MediaQueryContext
//------------------------------------------------------------------

css3Parser::MediaQueryContext::MediaQueryContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

std::vector<css3Parser::WsContext*> css3Parser::MediaQueryContext::ws()
{
	return getRuleContexts<css3Parser::WsContext>();
}

css3Parser::WsContext* css3Parser::MediaQueryContext::ws(size_t i)
{
	return getRuleContext<css3Parser::WsContext>(i);
}

css3Parser::MediaTypeContext* css3Parser::MediaQueryContext::mediaType()
{
	return getRuleContext<css3Parser::MediaTypeContext>(0);
}

std::vector<tree::TerminalNode*> css3Parser::MediaQueryContext::And()
{
	return getTokens(css3Parser::And);
}

tree::TerminalNode* css3Parser::MediaQueryContext::And(size_t i)
{
	return getToken(css3Parser::And, i);
}

std::vector<css3Parser::MediaExpressionContext*>
css3Parser::MediaQueryContext::mediaExpression()
{
	return getRuleContexts<css3Parser::MediaExpressionContext>();
}

css3Parser::MediaExpressionContext*
css3Parser::MediaQueryContext::mediaExpression(size_t i)
{
	return getRuleContext<css3Parser::MediaExpressionContext>(i);
}

tree::TerminalNode* css3Parser::MediaQueryContext::MediaOnly()
{
	return getToken(css3Parser::MediaOnly, 0);
}

tree::TerminalNode* css3Parser::MediaQueryContext::Not()
{
	return getToken(css3Parser::Not, 0);
}

size_t css3Parser::MediaQueryContext::getRuleIndex() const
{
	return css3Parser::RuleMediaQuery;
}

void css3Parser::MediaQueryContext::enterRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterMediaQuery(this);
}

void css3Parser::MediaQueryContext::exitRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitMediaQuery(this);
}

css3Parser::MediaQueryContext* css3Parser::mediaQuery()
{
	MediaQueryContext* _localctx =
		_tracker.createInstance<MediaQueryContext>(_ctx, getState());
	enterRule(_localctx, 14, css3Parser::RuleMediaQuery);
	size_t _la = 0;

	auto onExit = finally([=] { exitRule(); });
	try
	{
		size_t alt;
		setState(322);
		_errHandler->sync(this);
		switch (_input->LA(1))
		{
		case css3Parser::Comment:
		case css3Parser::Space:
		case css3Parser::MediaOnly:
		case css3Parser::Not:
		case css3Parser::And:
		case css3Parser::Or:
		case css3Parser::From:
		case css3Parser::To:
		case css3Parser::Ident:
		{
			enterOuterAlt(_localctx, 1);
			setState(298);
			_errHandler->sync(this);

			switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
				_input, 15, _ctx))
			{
			case 1:
			{
				setState(297);
				_la = _input->LA(1);
				if (!(_la == css3Parser::MediaOnly

						|| _la == css3Parser::Not))
				{
					_errHandler->recoverInline(this);
				}
				else
				{
					_errHandler->reportMatch(this);
					consume();
				}
				break;
			}
			}
			setState(300);
			ws();
			setState(301);
			mediaType();
			setState(302);
			ws();
			setState(309);
			_errHandler->sync(this);
			alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
				_input, 16, _ctx);
			while (alt != 2 && alt != atn::ATN::INVALID_ALT_NUMBER)
			{
				if (alt == 1)
				{
					setState(303);
					match(css3Parser::And);
					setState(304);
					ws();
					setState(305);
					mediaExpression();
				}
				setState(311);
				_errHandler->sync(this);
				alt =
					getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
						_input, 16, _ctx);
			}
			break;
		}

		case css3Parser::T__1:
		{
			enterOuterAlt(_localctx, 2);
			setState(312);
			mediaExpression();
			setState(319);
			_errHandler->sync(this);
			alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
				_input, 17, _ctx);
			while (alt != 2 && alt != atn::ATN::INVALID_ALT_NUMBER)
			{
				if (alt == 1)
				{
					setState(313);
					match(css3Parser::And);
					setState(314);
					ws();
					setState(315);
					mediaExpression();
				}
				setState(321);
				_errHandler->sync(this);
				alt =
					getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
						_input, 17, _ctx);
			}
			break;
		}

		default:
			throw NoViableAltException(this);
		}
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- MediaTypeContext
//------------------------------------------------------------------

css3Parser::MediaTypeContext::MediaTypeContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

css3Parser::IdentContext* css3Parser::MediaTypeContext::ident()
{
	return getRuleContext<css3Parser::IdentContext>(0);
}

size_t css3Parser::MediaTypeContext::getRuleIndex() const
{
	return css3Parser::RuleMediaType;
}

void css3Parser::MediaTypeContext::enterRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterMediaType(this);
}

void css3Parser::MediaTypeContext::exitRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitMediaType(this);
}

css3Parser::MediaTypeContext* css3Parser::mediaType()
{
	MediaTypeContext* _localctx =
		_tracker.createInstance<MediaTypeContext>(_ctx, getState());
	enterRule(_localctx, 16, css3Parser::RuleMediaType);

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(324);
		ident();
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- MediaExpressionContext
//------------------------------------------------------------------

css3Parser::MediaExpressionContext::MediaExpressionContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

std::vector<css3Parser::WsContext*> css3Parser::MediaExpressionContext::ws()
{
	return getRuleContexts<css3Parser::WsContext>();
}

css3Parser::WsContext* css3Parser::MediaExpressionContext::ws(size_t i)
{
	return getRuleContext<css3Parser::WsContext>(i);
}

css3Parser::MediaFeatureContext*
css3Parser::MediaExpressionContext::mediaFeature()
{
	return getRuleContext<css3Parser::MediaFeatureContext>(0);
}

css3Parser::ExprContext* css3Parser::MediaExpressionContext::expr()
{
	return getRuleContext<css3Parser::ExprContext>(0);
}

size_t css3Parser::MediaExpressionContext::getRuleIndex() const
{
	return css3Parser::RuleMediaExpression;
}

void css3Parser::MediaExpressionContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterMediaExpression(this);
}

void css3Parser::MediaExpressionContext::exitRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitMediaExpression(this);
}

css3Parser::MediaExpressionContext* css3Parser::mediaExpression()
{
	MediaExpressionContext* _localctx =
		_tracker.createInstance<MediaExpressionContext>(_ctx, getState());
	enterRule(_localctx, 18, css3Parser::RuleMediaExpression);
	size_t _la = 0;

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(326);
		match(css3Parser::T__1);
		setState(327);
		ws();
		setState(328);
		mediaFeature();
		setState(333);
		_errHandler->sync(this);

		_la = _input->LA(1);
		if (_la == css3Parser::T__2)
		{
			setState(329);
			match(css3Parser::T__2);
			setState(330);
			ws();
			setState(331);
			expr();
		}
		setState(335);
		match(css3Parser::T__3);
		setState(336);
		ws();
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- MediaFeatureContext
//------------------------------------------------------------------

css3Parser::MediaFeatureContext::MediaFeatureContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

css3Parser::IdentContext* css3Parser::MediaFeatureContext::ident()
{
	return getRuleContext<css3Parser::IdentContext>(0);
}

css3Parser::WsContext* css3Parser::MediaFeatureContext::ws()
{
	return getRuleContext<css3Parser::WsContext>(0);
}

size_t css3Parser::MediaFeatureContext::getRuleIndex() const
{
	return css3Parser::RuleMediaFeature;
}

void css3Parser::MediaFeatureContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterMediaFeature(this);
}

void css3Parser::MediaFeatureContext::exitRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitMediaFeature(this);
}

css3Parser::MediaFeatureContext* css3Parser::mediaFeature()
{
	MediaFeatureContext* _localctx =
		_tracker.createInstance<MediaFeatureContext>(_ctx, getState());
	enterRule(_localctx, 20, css3Parser::RuleMediaFeature);

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(338);
		ident();
		setState(339);
		ws();
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- PageContext
//------------------------------------------------------------------

css3Parser::PageContext::PageContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

tree::TerminalNode* css3Parser::PageContext::Page()
{
	return getToken(css3Parser::Page, 0);
}

std::vector<css3Parser::WsContext*> css3Parser::PageContext::ws()
{
	return getRuleContexts<css3Parser::WsContext>();
}

css3Parser::WsContext* css3Parser::PageContext::ws(size_t i)
{
	return getRuleContext<css3Parser::WsContext>(i);
}

css3Parser::PseudoPageContext* css3Parser::PageContext::pseudoPage()
{
	return getRuleContext<css3Parser::PseudoPageContext>(0);
}

std::vector<css3Parser::DeclarationContext*>
css3Parser::PageContext::declaration()
{
	return getRuleContexts<css3Parser::DeclarationContext>();
}

css3Parser::DeclarationContext* css3Parser::PageContext::declaration(size_t i)
{
	return getRuleContext<css3Parser::DeclarationContext>(i);
}

size_t css3Parser::PageContext::getRuleIndex() const
{
	return css3Parser::RulePage;
}

void css3Parser::PageContext::enterRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterPage(this);
}

void css3Parser::PageContext::exitRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitPage(this);
}

css3Parser::PageContext* css3Parser::page()
{
	PageContext* _localctx =
		_tracker.createInstance<PageContext>(_ctx, getState());
	enterRule(_localctx, 22, css3Parser::RulePage);
	size_t _la = 0;

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(341);
		match(css3Parser::Page);
		setState(342);
		ws();
		setState(344);
		_errHandler->sync(this);

		_la = _input->LA(1);
		if (_la == css3Parser::T__2)
		{
			setState(343);
			pseudoPage();
		}
		setState(346);
		match(css3Parser::T__4);
		setState(347);
		ws();
		setState(349);
		_errHandler->sync(this);

		_la = _input->LA(1);
		if ((((_la & ~0x3fULL) == 0) &&
				((1ULL << _la) &
					((1ULL << css3Parser::T__6) | (1ULL << css3Parser::T__13) |
						(1ULL << css3Parser::MediaOnly) |
						(1ULL << css3Parser::Not) | (1ULL << css3Parser::And) |
						(1ULL << css3Parser::Or) | (1ULL << css3Parser::From) |
						(1ULL << css3Parser::To) |
						(1ULL << css3Parser::Variable) |
						(1ULL << css3Parser::Ident))) != 0))
		{
			setState(348);
			declaration();
		}
		setState(358);
		_errHandler->sync(this);
		_la = _input->LA(1);
		while (_la == css3Parser::T__0)
		{
			setState(351);
			match(css3Parser::T__0);
			setState(352);
			ws();
			setState(354);
			_errHandler->sync(this);

			_la = _input->LA(1);
			if ((((_la & ~0x3fULL) == 0) &&
					((1ULL << _la) &
						((1ULL << css3Parser::T__6) |
							(1ULL << css3Parser::T__13) |
							(1ULL << css3Parser::MediaOnly) |
							(1ULL << css3Parser::Not) |
							(1ULL << css3Parser::And) |
							(1ULL << css3Parser::Or) |
							(1ULL << css3Parser::From) |
							(1ULL << css3Parser::To) |
							(1ULL << css3Parser::Variable) |
							(1ULL << css3Parser::Ident))) != 0))
			{
				setState(353);
				declaration();
			}
			setState(360);
			_errHandler->sync(this);
			_la = _input->LA(1);
		}
		setState(361);
		match(css3Parser::T__5);
		setState(362);
		ws();
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- PseudoPageContext
//------------------------------------------------------------------

css3Parser::PseudoPageContext::PseudoPageContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

css3Parser::IdentContext* css3Parser::PseudoPageContext::ident()
{
	return getRuleContext<css3Parser::IdentContext>(0);
}

css3Parser::WsContext* css3Parser::PseudoPageContext::ws()
{
	return getRuleContext<css3Parser::WsContext>(0);
}

size_t css3Parser::PseudoPageContext::getRuleIndex() const
{
	return css3Parser::RulePseudoPage;
}

void css3Parser::PseudoPageContext::enterRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterPseudoPage(this);
}

void css3Parser::PseudoPageContext::exitRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitPseudoPage(this);
}

css3Parser::PseudoPageContext* css3Parser::pseudoPage()
{
	PseudoPageContext* _localctx =
		_tracker.createInstance<PseudoPageContext>(_ctx, getState());
	enterRule(_localctx, 24, css3Parser::RulePseudoPage);

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(364);
		match(css3Parser::T__2);
		setState(365);
		ident();
		setState(366);
		ws();
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- SelectorGroupContext
//------------------------------------------------------------------

css3Parser::SelectorGroupContext::SelectorGroupContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

std::vector<css3Parser::SelectorContext*>
css3Parser::SelectorGroupContext::selector()
{
	return getRuleContexts<css3Parser::SelectorContext>();
}

css3Parser::SelectorContext* css3Parser::SelectorGroupContext::selector(
	size_t i)
{
	return getRuleContext<css3Parser::SelectorContext>(i);
}

std::vector<tree::TerminalNode*> css3Parser::SelectorGroupContext::Comma()
{
	return getTokens(css3Parser::Comma);
}

tree::TerminalNode* css3Parser::SelectorGroupContext::Comma(size_t i)
{
	return getToken(css3Parser::Comma, i);
}

std::vector<css3Parser::WsContext*> css3Parser::SelectorGroupContext::ws()
{
	return getRuleContexts<css3Parser::WsContext>();
}

css3Parser::WsContext* css3Parser::SelectorGroupContext::ws(size_t i)
{
	return getRuleContext<css3Parser::WsContext>(i);
}

size_t css3Parser::SelectorGroupContext::getRuleIndex() const
{
	return css3Parser::RuleSelectorGroup;
}

void css3Parser::SelectorGroupContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterSelectorGroup(this);
}

void css3Parser::SelectorGroupContext::exitRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitSelectorGroup(this);
}

css3Parser::SelectorGroupContext* css3Parser::selectorGroup()
{
	SelectorGroupContext* _localctx =
		_tracker.createInstance<SelectorGroupContext>(_ctx, getState());
	enterRule(_localctx, 26, css3Parser::RuleSelectorGroup);
	size_t _la = 0;

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(368);
		selector();
		setState(375);
		_errHandler->sync(this);
		_la = _input->LA(1);
		while (_la == css3Parser::Comma)
		{
			setState(369);
			match(css3Parser::Comma);
			setState(370);
			ws();
			setState(371);
			selector();
			setState(377);
			_errHandler->sync(this);
			_la = _input->LA(1);
		}
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- SelectorContext
//------------------------------------------------------------------

css3Parser::SelectorContext::SelectorContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

std::vector<css3Parser::SimpleSelectorSequenceContext*>
css3Parser::SelectorContext::simpleSelectorSequence()
{
	return getRuleContexts<css3Parser::SimpleSelectorSequenceContext>();
}

css3Parser::SimpleSelectorSequenceContext*
css3Parser::SelectorContext::simpleSelectorSequence(size_t i)
{
	return getRuleContext<css3Parser::SimpleSelectorSequenceContext>(i);
}

std::vector<css3Parser::WsContext*> css3Parser::SelectorContext::ws()
{
	return getRuleContexts<css3Parser::WsContext>();
}

css3Parser::WsContext* css3Parser::SelectorContext::ws(size_t i)
{
	return getRuleContext<css3Parser::WsContext>(i);
}

std::vector<css3Parser::CombinatorContext*>
css3Parser::SelectorContext::combinator()
{
	return getRuleContexts<css3Parser::CombinatorContext>();
}

css3Parser::CombinatorContext* css3Parser::SelectorContext::combinator(size_t i)
{
	return getRuleContext<css3Parser::CombinatorContext>(i);
}

size_t css3Parser::SelectorContext::getRuleIndex() const
{
	return css3Parser::RuleSelector;
}

void css3Parser::SelectorContext::enterRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterSelector(this);
}

void css3Parser::SelectorContext::exitRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitSelector(this);
}

css3Parser::SelectorContext* css3Parser::selector()
{
	SelectorContext* _localctx =
		_tracker.createInstance<SelectorContext>(_ctx, getState());
	enterRule(_localctx, 28, css3Parser::RuleSelector);
	size_t _la = 0;

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(378);
		simpleSelectorSequence();
		setState(379);
		ws();
		setState(386);
		_errHandler->sync(this);
		_la = _input->LA(1);
		while ((((_la & ~0x3fULL) == 0) &&
			((1ULL << _la) &
				((1ULL << css3Parser::Space) | (1ULL << css3Parser::Plus) |
					(1ULL << css3Parser::Greater) |
					(1ULL << css3Parser::Tilde))) != 0))
		{
			setState(380);
			combinator();
			setState(381);
			simpleSelectorSequence();
			setState(382);
			ws();
			setState(388);
			_errHandler->sync(this);
			_la = _input->LA(1);
		}
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- CombinatorContext
//------------------------------------------------------------------

css3Parser::CombinatorContext::CombinatorContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

tree::TerminalNode* css3Parser::CombinatorContext::Plus()
{
	return getToken(css3Parser::Plus, 0);
}

css3Parser::WsContext* css3Parser::CombinatorContext::ws()
{
	return getRuleContext<css3Parser::WsContext>(0);
}

tree::TerminalNode* css3Parser::CombinatorContext::Greater()
{
	return getToken(css3Parser::Greater, 0);
}

tree::TerminalNode* css3Parser::CombinatorContext::Tilde()
{
	return getToken(css3Parser::Tilde, 0);
}

tree::TerminalNode* css3Parser::CombinatorContext::Space()
{
	return getToken(css3Parser::Space, 0);
}

size_t css3Parser::CombinatorContext::getRuleIndex() const
{
	return css3Parser::RuleCombinator;
}

void css3Parser::CombinatorContext::enterRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterCombinator(this);
}

void css3Parser::CombinatorContext::exitRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitCombinator(this);
}

css3Parser::CombinatorContext* css3Parser::combinator()
{
	CombinatorContext* _localctx =
		_tracker.createInstance<CombinatorContext>(_ctx, getState());
	enterRule(_localctx, 30, css3Parser::RuleCombinator);

	auto onExit = finally([=] { exitRule(); });
	try
	{
		setState(397);
		_errHandler->sync(this);
		switch (_input->LA(1))
		{
		case css3Parser::Plus:
		{
			enterOuterAlt(_localctx, 1);
			setState(389);
			match(css3Parser::Plus);
			setState(390);
			ws();
			break;
		}

		case css3Parser::Greater:
		{
			enterOuterAlt(_localctx, 2);
			setState(391);
			match(css3Parser::Greater);
			setState(392);
			ws();
			break;
		}

		case css3Parser::Tilde:
		{
			enterOuterAlt(_localctx, 3);
			setState(393);
			match(css3Parser::Tilde);
			setState(394);
			ws();
			break;
		}

		case css3Parser::Space:
		{
			enterOuterAlt(_localctx, 4);
			setState(395);
			match(css3Parser::Space);
			setState(396);
			ws();
			break;
		}

		default:
			throw NoViableAltException(this);
		}
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- SimpleSelectorSequenceContext
//------------------------------------------------------------------

css3Parser::SimpleSelectorSequenceContext::SimpleSelectorSequenceContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

css3Parser::TypeSelectorContext*
css3Parser::SimpleSelectorSequenceContext::typeSelector()
{
	return getRuleContext<css3Parser::TypeSelectorContext>(0);
}

css3Parser::UniversalContext*
css3Parser::SimpleSelectorSequenceContext::universal()
{
	return getRuleContext<css3Parser::UniversalContext>(0);
}

std::vector<tree::TerminalNode*>
css3Parser::SimpleSelectorSequenceContext::Hash()
{
	return getTokens(css3Parser::Hash);
}

tree::TerminalNode* css3Parser::SimpleSelectorSequenceContext::Hash(size_t i)
{
	return getToken(css3Parser::Hash, i);
}

std::vector<css3Parser::ClassNameContext*>
css3Parser::SimpleSelectorSequenceContext::className()
{
	return getRuleContexts<css3Parser::ClassNameContext>();
}

css3Parser::ClassNameContext*
css3Parser::SimpleSelectorSequenceContext::className(size_t i)
{
	return getRuleContext<css3Parser::ClassNameContext>(i);
}

std::vector<css3Parser::AttribContext*>
css3Parser::SimpleSelectorSequenceContext::attrib()
{
	return getRuleContexts<css3Parser::AttribContext>();
}

css3Parser::AttribContext* css3Parser::SimpleSelectorSequenceContext::attrib(
	size_t i)
{
	return getRuleContext<css3Parser::AttribContext>(i);
}

std::vector<css3Parser::PseudoContext*>
css3Parser::SimpleSelectorSequenceContext::pseudo()
{
	return getRuleContexts<css3Parser::PseudoContext>();
}

css3Parser::PseudoContext* css3Parser::SimpleSelectorSequenceContext::pseudo(
	size_t i)
{
	return getRuleContext<css3Parser::PseudoContext>(i);
}

std::vector<css3Parser::NegationContext*>
css3Parser::SimpleSelectorSequenceContext::negation()
{
	return getRuleContexts<css3Parser::NegationContext>();
}

css3Parser::NegationContext*
css3Parser::SimpleSelectorSequenceContext::negation(size_t i)
{
	return getRuleContext<css3Parser::NegationContext>(i);
}

size_t css3Parser::SimpleSelectorSequenceContext::getRuleIndex() const
{
	return css3Parser::RuleSimpleSelectorSequence;
}

void css3Parser::SimpleSelectorSequenceContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterSimpleSelectorSequence(this);
}

void css3Parser::SimpleSelectorSequenceContext::exitRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitSimpleSelectorSequence(this);
}

css3Parser::SimpleSelectorSequenceContext* css3Parser::simpleSelectorSequence()
{
	SimpleSelectorSequenceContext* _localctx =
		_tracker.createInstance<SimpleSelectorSequenceContext>(
			_ctx, getState());
	enterRule(_localctx, 32, css3Parser::RuleSimpleSelectorSequence);
	size_t _la = 0;

	auto onExit = finally([=] { exitRule(); });
	try
	{
		setState(422);
		_errHandler->sync(this);
		switch (_input->LA(1))
		{
		case css3Parser::T__6:
		case css3Parser::T__7:
		case css3Parser::MediaOnly:
		case css3Parser::Not:
		case css3Parser::And:
		case css3Parser::Or:
		case css3Parser::From:
		case css3Parser::To:
		case css3Parser::Ident:
		{
			enterOuterAlt(_localctx, 1);
			setState(401);
			_errHandler->sync(this);
			switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
				_input, 27, _ctx))
			{
			case 1:
			{
				setState(399);
				typeSelector();
				break;
			}

			case 2:
			{
				setState(400);
				universal();
				break;
			}
			}
			setState(410);
			_errHandler->sync(this);
			_la = _input->LA(1);
			while ((((_la & ~0x3fULL) == 0) &&
				((1ULL << _la) &
					((1ULL << css3Parser::T__2) | (1ULL << css3Parser::T__8) |
						(1ULL << css3Parser::T__9) |
						(1ULL << css3Parser::Hash) |
						(1ULL << css3Parser::PseudoNot))) != 0))
			{
				setState(408);
				_errHandler->sync(this);
				switch (_input->LA(1))
				{
				case css3Parser::Hash:
				{
					setState(403);
					match(css3Parser::Hash);
					break;
				}

				case css3Parser::T__8:
				{
					setState(404);
					className();
					break;
				}

				case css3Parser::T__9:
				{
					setState(405);
					attrib();
					break;
				}

				case css3Parser::T__2:
				{
					setState(406);
					pseudo();
					break;
				}

				case css3Parser::PseudoNot:
				{
					setState(407);
					negation();
					break;
				}

				default:
					throw NoViableAltException(this);
				}
				setState(412);
				_errHandler->sync(this);
				_la = _input->LA(1);
			}
			break;
		}

		case css3Parser::T__2:
		case css3Parser::T__8:
		case css3Parser::T__9:
		case css3Parser::Hash:
		case css3Parser::PseudoNot:
		{
			enterOuterAlt(_localctx, 2);
			setState(418);
			_errHandler->sync(this);
			_la = _input->LA(1);
			do
			{
				setState(418);
				_errHandler->sync(this);
				switch (_input->LA(1))
				{
				case css3Parser::Hash:
				{
					setState(413);
					match(css3Parser::Hash);
					break;
				}

				case css3Parser::T__8:
				{
					setState(414);
					className();
					break;
				}

				case css3Parser::T__9:
				{
					setState(415);
					attrib();
					break;
				}

				case css3Parser::T__2:
				{
					setState(416);
					pseudo();
					break;
				}

				case css3Parser::PseudoNot:
				{
					setState(417);
					negation();
					break;
				}

				default:
					throw NoViableAltException(this);
				}
				setState(420);
				_errHandler->sync(this);
				_la = _input->LA(1);
			} while ((((_la & ~0x3fULL) == 0) &&
				((1ULL << _la) &
					((1ULL << css3Parser::T__2) | (1ULL << css3Parser::T__8) |
						(1ULL << css3Parser::T__9) |
						(1ULL << css3Parser::Hash) |
						(1ULL << css3Parser::PseudoNot))) != 0));
			break;
		}

		default:
			throw NoViableAltException(this);
		}
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- TypeSelectorContext
//------------------------------------------------------------------

css3Parser::TypeSelectorContext::TypeSelectorContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

css3Parser::ElementNameContext* css3Parser::TypeSelectorContext::elementName()
{
	return getRuleContext<css3Parser::ElementNameContext>(0);
}

css3Parser::TypeNamespacePrefixContext*
css3Parser::TypeSelectorContext::typeNamespacePrefix()
{
	return getRuleContext<css3Parser::TypeNamespacePrefixContext>(0);
}

size_t css3Parser::TypeSelectorContext::getRuleIndex() const
{
	return css3Parser::RuleTypeSelector;
}

void css3Parser::TypeSelectorContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterTypeSelector(this);
}

void css3Parser::TypeSelectorContext::exitRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitTypeSelector(this);
}

css3Parser::TypeSelectorContext* css3Parser::typeSelector()
{
	TypeSelectorContext* _localctx =
		_tracker.createInstance<TypeSelectorContext>(_ctx, getState());
	enterRule(_localctx, 34, css3Parser::RuleTypeSelector);

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(425);
		_errHandler->sync(this);

		switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
			_input, 33, _ctx))
		{
		case 1:
		{
			setState(424);
			typeNamespacePrefix();
			break;
		}
		}
		setState(427);
		elementName();
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- TypeNamespacePrefixContext
//------------------------------------------------------------------

css3Parser::TypeNamespacePrefixContext::TypeNamespacePrefixContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

css3Parser::IdentContext* css3Parser::TypeNamespacePrefixContext::ident()
{
	return getRuleContext<css3Parser::IdentContext>(0);
}

size_t css3Parser::TypeNamespacePrefixContext::getRuleIndex() const
{
	return css3Parser::RuleTypeNamespacePrefix;
}

void css3Parser::TypeNamespacePrefixContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterTypeNamespacePrefix(this);
}

void css3Parser::TypeNamespacePrefixContext::exitRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitTypeNamespacePrefix(this);
}

css3Parser::TypeNamespacePrefixContext* css3Parser::typeNamespacePrefix()
{
	TypeNamespacePrefixContext* _localctx =
		_tracker.createInstance<TypeNamespacePrefixContext>(_ctx, getState());
	enterRule(_localctx, 36, css3Parser::RuleTypeNamespacePrefix);

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(431);
		_errHandler->sync(this);
		switch (_input->LA(1))
		{
		case css3Parser::MediaOnly:
		case css3Parser::Not:
		case css3Parser::And:
		case css3Parser::Or:
		case css3Parser::From:
		case css3Parser::To:
		case css3Parser::Ident:
		{
			setState(429);
			ident();
			break;
		}

		case css3Parser::T__6:
		{
			setState(430);
			match(css3Parser::T__6);
			break;
		}

		case css3Parser::T__7:
		{
			break;
		}

		default:
			break;
		}
		setState(433);
		match(css3Parser::T__7);
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- ElementNameContext
//------------------------------------------------------------------

css3Parser::ElementNameContext::ElementNameContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

css3Parser::IdentContext* css3Parser::ElementNameContext::ident()
{
	return getRuleContext<css3Parser::IdentContext>(0);
}

size_t css3Parser::ElementNameContext::getRuleIndex() const
{
	return css3Parser::RuleElementName;
}

void css3Parser::ElementNameContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterElementName(this);
}

void css3Parser::ElementNameContext::exitRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitElementName(this);
}

css3Parser::ElementNameContext* css3Parser::elementName()
{
	ElementNameContext* _localctx =
		_tracker.createInstance<ElementNameContext>(_ctx, getState());
	enterRule(_localctx, 38, css3Parser::RuleElementName);

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(435);
		ident();
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- UniversalContext
//------------------------------------------------------------------

css3Parser::UniversalContext::UniversalContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

css3Parser::TypeNamespacePrefixContext*
css3Parser::UniversalContext::typeNamespacePrefix()
{
	return getRuleContext<css3Parser::TypeNamespacePrefixContext>(0);
}

size_t css3Parser::UniversalContext::getRuleIndex() const
{
	return css3Parser::RuleUniversal;
}

void css3Parser::UniversalContext::enterRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterUniversal(this);
}

void css3Parser::UniversalContext::exitRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitUniversal(this);
}

css3Parser::UniversalContext* css3Parser::universal()
{
	UniversalContext* _localctx =
		_tracker.createInstance<UniversalContext>(_ctx, getState());
	enterRule(_localctx, 40, css3Parser::RuleUniversal);

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(438);
		_errHandler->sync(this);

		switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
			_input, 35, _ctx))
		{
		case 1:
		{
			setState(437);
			typeNamespacePrefix();
			break;
		}
		}
		setState(440);
		match(css3Parser::T__6);
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- ClassNameContext
//------------------------------------------------------------------

css3Parser::ClassNameContext::ClassNameContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

css3Parser::IdentContext* css3Parser::ClassNameContext::ident()
{
	return getRuleContext<css3Parser::IdentContext>(0);
}

size_t css3Parser::ClassNameContext::getRuleIndex() const
{
	return css3Parser::RuleClassName;
}

void css3Parser::ClassNameContext::enterRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterClassName(this);
}

void css3Parser::ClassNameContext::exitRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitClassName(this);
}

css3Parser::ClassNameContext* css3Parser::className()
{
	ClassNameContext* _localctx =
		_tracker.createInstance<ClassNameContext>(_ctx, getState());
	enterRule(_localctx, 42, css3Parser::RuleClassName);

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(442);
		match(css3Parser::T__8);
		setState(443);
		ident();
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- AttribContext
//------------------------------------------------------------------

css3Parser::AttribContext::AttribContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

std::vector<css3Parser::WsContext*> css3Parser::AttribContext::ws()
{
	return getRuleContexts<css3Parser::WsContext>();
}

css3Parser::WsContext* css3Parser::AttribContext::ws(size_t i)
{
	return getRuleContext<css3Parser::WsContext>(i);
}

std::vector<css3Parser::IdentContext*> css3Parser::AttribContext::ident()
{
	return getRuleContexts<css3Parser::IdentContext>();
}

css3Parser::IdentContext* css3Parser::AttribContext::ident(size_t i)
{
	return getRuleContext<css3Parser::IdentContext>(i);
}

css3Parser::TypeNamespacePrefixContext*
css3Parser::AttribContext::typeNamespacePrefix()
{
	return getRuleContext<css3Parser::TypeNamespacePrefixContext>(0);
}

tree::TerminalNode* css3Parser::AttribContext::PrefixMatch()
{
	return getToken(css3Parser::PrefixMatch, 0);
}

tree::TerminalNode* css3Parser::AttribContext::SuffixMatch()
{
	return getToken(css3Parser::SuffixMatch, 0);
}

tree::TerminalNode* css3Parser::AttribContext::SubstringMatch()
{
	return getToken(css3Parser::SubstringMatch, 0);
}

tree::TerminalNode* css3Parser::AttribContext::Includes()
{
	return getToken(css3Parser::Includes, 0);
}

tree::TerminalNode* css3Parser::AttribContext::DashMatch()
{
	return getToken(css3Parser::DashMatch, 0);
}

tree::TerminalNode* css3Parser::AttribContext::String_()
{
	return getToken(css3Parser::String_, 0);
}

size_t css3Parser::AttribContext::getRuleIndex() const
{
	return css3Parser::RuleAttrib;
}

void css3Parser::AttribContext::enterRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterAttrib(this);
}

void css3Parser::AttribContext::exitRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitAttrib(this);
}

css3Parser::AttribContext* css3Parser::attrib()
{
	AttribContext* _localctx =
		_tracker.createInstance<AttribContext>(_ctx, getState());
	enterRule(_localctx, 44, css3Parser::RuleAttrib);
	size_t _la = 0;

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(445);
		match(css3Parser::T__9);
		setState(446);
		ws();
		setState(448);
		_errHandler->sync(this);

		switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
			_input, 36, _ctx))
		{
		case 1:
		{
			setState(447);
			typeNamespacePrefix();
			break;
		}
		}
		setState(450);
		ident();
		setState(451);
		ws();
		setState(460);
		_errHandler->sync(this);

		_la = _input->LA(1);
		if ((((_la & ~0x3fULL) == 0) &&
				((1ULL << _la) &
					((1ULL << css3Parser::T__10) |
						(1ULL << css3Parser::Includes) |
						(1ULL << css3Parser::DashMatch) |
						(1ULL << css3Parser::PrefixMatch) |
						(1ULL << css3Parser::SuffixMatch) |
						(1ULL << css3Parser::SubstringMatch))) != 0))
		{
			setState(452);
			_la = _input->LA(1);
			if (!((((_la & ~0x3fULL) == 0) &&
					((1ULL << _la) &
						((1ULL << css3Parser::T__10) |
							(1ULL << css3Parser::Includes) |
							(1ULL << css3Parser::DashMatch) |
							(1ULL << css3Parser::PrefixMatch) |
							(1ULL << css3Parser::SuffixMatch) |
							(1ULL << css3Parser::SubstringMatch))) != 0)))
			{
				_errHandler->recoverInline(this);
			}
			else
			{
				_errHandler->reportMatch(this);
				consume();
			}
			setState(453);
			ws();
			setState(456);
			_errHandler->sync(this);
			switch (_input->LA(1))
			{
			case css3Parser::MediaOnly:
			case css3Parser::Not:
			case css3Parser::And:
			case css3Parser::Or:
			case css3Parser::From:
			case css3Parser::To:
			case css3Parser::Ident:
			{
				setState(454);
				ident();
				break;
			}

			case css3Parser::String_:
			{
				setState(455);
				match(css3Parser::String_);
				break;
			}

			default:
				throw NoViableAltException(this);
			}
			setState(458);
			ws();
		}
		setState(462);
		match(css3Parser::T__11);
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- PseudoContext
//------------------------------------------------------------------

css3Parser::PseudoContext::PseudoContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

css3Parser::IdentContext* css3Parser::PseudoContext::ident()
{
	return getRuleContext<css3Parser::IdentContext>(0);
}

css3Parser::FunctionalPseudoContext*
css3Parser::PseudoContext::functionalPseudo()
{
	return getRuleContext<css3Parser::FunctionalPseudoContext>(0);
}

size_t css3Parser::PseudoContext::getRuleIndex() const
{
	return css3Parser::RulePseudo;
}

void css3Parser::PseudoContext::enterRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterPseudo(this);
}

void css3Parser::PseudoContext::exitRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitPseudo(this);
}

css3Parser::PseudoContext* css3Parser::pseudo()
{
	PseudoContext* _localctx =
		_tracker.createInstance<PseudoContext>(_ctx, getState());
	enterRule(_localctx, 46, css3Parser::RulePseudo);
	size_t _la = 0;

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(464);
		match(css3Parser::T__2);
		setState(466);
		_errHandler->sync(this);

		_la = _input->LA(1);
		if (_la == css3Parser::T__2)
		{
			setState(465);
			match(css3Parser::T__2);
		}
		setState(470);
		_errHandler->sync(this);
		switch (_input->LA(1))
		{
		case css3Parser::MediaOnly:
		case css3Parser::Not:
		case css3Parser::And:
		case css3Parser::Or:
		case css3Parser::From:
		case css3Parser::To:
		case css3Parser::Ident:
		{
			setState(468);
			ident();
			break;
		}

		case css3Parser::Function_:
		{
			setState(469);
			functionalPseudo();
			break;
		}

		default:
			throw NoViableAltException(this);
		}
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- FunctionalPseudoContext
//------------------------------------------------------------------

css3Parser::FunctionalPseudoContext::FunctionalPseudoContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

tree::TerminalNode* css3Parser::FunctionalPseudoContext::Function_()
{
	return getToken(css3Parser::Function_, 0);
}

css3Parser::WsContext* css3Parser::FunctionalPseudoContext::ws()
{
	return getRuleContext<css3Parser::WsContext>(0);
}

css3Parser::ExpressionContext* css3Parser::FunctionalPseudoContext::expression()
{
	return getRuleContext<css3Parser::ExpressionContext>(0);
}

size_t css3Parser::FunctionalPseudoContext::getRuleIndex() const
{
	return css3Parser::RuleFunctionalPseudo;
}

void css3Parser::FunctionalPseudoContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterFunctionalPseudo(this);
}

void css3Parser::FunctionalPseudoContext::exitRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitFunctionalPseudo(this);
}

css3Parser::FunctionalPseudoContext* css3Parser::functionalPseudo()
{
	FunctionalPseudoContext* _localctx =
		_tracker.createInstance<FunctionalPseudoContext>(_ctx, getState());
	enterRule(_localctx, 48, css3Parser::RuleFunctionalPseudo);

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(472);
		match(css3Parser::Function_);
		setState(473);
		ws();
		setState(474);
		expression();
		setState(475);
		match(css3Parser::T__3);
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- ExpressionContext
//------------------------------------------------------------------

css3Parser::ExpressionContext::ExpressionContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

std::vector<css3Parser::WsContext*> css3Parser::ExpressionContext::ws()
{
	return getRuleContexts<css3Parser::WsContext>();
}

css3Parser::WsContext* css3Parser::ExpressionContext::ws(size_t i)
{
	return getRuleContext<css3Parser::WsContext>(i);
}

std::vector<tree::TerminalNode*> css3Parser::ExpressionContext::Plus()
{
	return getTokens(css3Parser::Plus);
}

tree::TerminalNode* css3Parser::ExpressionContext::Plus(size_t i)
{
	return getToken(css3Parser::Plus, i);
}

std::vector<tree::TerminalNode*> css3Parser::ExpressionContext::Minus()
{
	return getTokens(css3Parser::Minus);
}

tree::TerminalNode* css3Parser::ExpressionContext::Minus(size_t i)
{
	return getToken(css3Parser::Minus, i);
}

std::vector<tree::TerminalNode*> css3Parser::ExpressionContext::Dimension()
{
	return getTokens(css3Parser::Dimension);
}

tree::TerminalNode* css3Parser::ExpressionContext::Dimension(size_t i)
{
	return getToken(css3Parser::Dimension, i);
}

std::vector<tree::TerminalNode*>
css3Parser::ExpressionContext::UnknownDimension()
{
	return getTokens(css3Parser::UnknownDimension);
}

tree::TerminalNode* css3Parser::ExpressionContext::UnknownDimension(size_t i)
{
	return getToken(css3Parser::UnknownDimension, i);
}

std::vector<tree::TerminalNode*> css3Parser::ExpressionContext::Number()
{
	return getTokens(css3Parser::Number);
}

tree::TerminalNode* css3Parser::ExpressionContext::Number(size_t i)
{
	return getToken(css3Parser::Number, i);
}

std::vector<tree::TerminalNode*> css3Parser::ExpressionContext::String_()
{
	return getTokens(css3Parser::String_);
}

tree::TerminalNode* css3Parser::ExpressionContext::String_(size_t i)
{
	return getToken(css3Parser::String_, i);
}

std::vector<css3Parser::IdentContext*> css3Parser::ExpressionContext::ident()
{
	return getRuleContexts<css3Parser::IdentContext>();
}

css3Parser::IdentContext* css3Parser::ExpressionContext::ident(size_t i)
{
	return getRuleContext<css3Parser::IdentContext>(i);
}

size_t css3Parser::ExpressionContext::getRuleIndex() const
{
	return css3Parser::RuleExpression;
}

void css3Parser::ExpressionContext::enterRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterExpression(this);
}

void css3Parser::ExpressionContext::exitRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitExpression(this);
}

css3Parser::ExpressionContext* css3Parser::expression()
{
	ExpressionContext* _localctx =
		_tracker.createInstance<ExpressionContext>(_ctx, getState());
	enterRule(_localctx, 50, css3Parser::RuleExpression);
	size_t _la = 0;

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(487);
		_errHandler->sync(this);
		_la = _input->LA(1);
		do
		{
			setState(484);
			_errHandler->sync(this);
			switch (_input->LA(1))
			{
			case css3Parser::Plus:
			{
				setState(477);
				match(css3Parser::Plus);
				break;
			}

			case css3Parser::Minus:
			{
				setState(478);
				match(css3Parser::Minus);
				break;
			}

			case css3Parser::Dimension:
			{
				setState(479);
				match(css3Parser::Dimension);
				break;
			}

			case css3Parser::UnknownDimension:
			{
				setState(480);
				match(css3Parser::UnknownDimension);
				break;
			}

			case css3Parser::Number:
			{
				setState(481);
				match(css3Parser::Number);
				break;
			}

			case css3Parser::String_:
			{
				setState(482);
				match(css3Parser::String_);
				break;
			}

			case css3Parser::MediaOnly:
			case css3Parser::Not:
			case css3Parser::And:
			case css3Parser::Or:
			case css3Parser::From:
			case css3Parser::To:
			case css3Parser::Ident:
			{
				setState(483);
				ident();
				break;
			}

			default:
				throw NoViableAltException(this);
			}
			setState(486);
			ws();
			setState(489);
			_errHandler->sync(this);
			_la = _input->LA(1);
		} while ((((_la & ~0x3fULL) == 0) &&
			((1ULL << _la) &
				((1ULL << css3Parser::MediaOnly) | (1ULL << css3Parser::Not) |
					(1ULL << css3Parser::And) |
					(1ULL << css3Parser::Dimension) |
					(1ULL << css3Parser::UnknownDimension) |
					(1ULL << css3Parser::Plus) | (1ULL << css3Parser::Minus) |
					(1ULL << css3Parser::Number) |
					(1ULL << css3Parser::String_) | (1ULL << css3Parser::Or) |
					(1ULL << css3Parser::From) | (1ULL << css3Parser::To) |
					(1ULL << css3Parser::Ident))) != 0));
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- NegationContext
//------------------------------------------------------------------

css3Parser::NegationContext::NegationContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

tree::TerminalNode* css3Parser::NegationContext::PseudoNot()
{
	return getToken(css3Parser::PseudoNot, 0);
}

std::vector<css3Parser::WsContext*> css3Parser::NegationContext::ws()
{
	return getRuleContexts<css3Parser::WsContext>();
}

css3Parser::WsContext* css3Parser::NegationContext::ws(size_t i)
{
	return getRuleContext<css3Parser::WsContext>(i);
}

css3Parser::NegationArgContext* css3Parser::NegationContext::negationArg()
{
	return getRuleContext<css3Parser::NegationArgContext>(0);
}

size_t css3Parser::NegationContext::getRuleIndex() const
{
	return css3Parser::RuleNegation;
}

void css3Parser::NegationContext::enterRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterNegation(this);
}

void css3Parser::NegationContext::exitRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitNegation(this);
}

css3Parser::NegationContext* css3Parser::negation()
{
	NegationContext* _localctx =
		_tracker.createInstance<NegationContext>(_ctx, getState());
	enterRule(_localctx, 52, css3Parser::RuleNegation);

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(491);
		match(css3Parser::PseudoNot);
		setState(492);
		ws();
		setState(493);
		negationArg();
		setState(494);
		ws();
		setState(495);
		match(css3Parser::T__3);
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- NegationArgContext
//------------------------------------------------------------------

css3Parser::NegationArgContext::NegationArgContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

css3Parser::TypeSelectorContext* css3Parser::NegationArgContext::typeSelector()
{
	return getRuleContext<css3Parser::TypeSelectorContext>(0);
}

css3Parser::UniversalContext* css3Parser::NegationArgContext::universal()
{
	return getRuleContext<css3Parser::UniversalContext>(0);
}

tree::TerminalNode* css3Parser::NegationArgContext::Hash()
{
	return getToken(css3Parser::Hash, 0);
}

css3Parser::ClassNameContext* css3Parser::NegationArgContext::className()
{
	return getRuleContext<css3Parser::ClassNameContext>(0);
}

css3Parser::AttribContext* css3Parser::NegationArgContext::attrib()
{
	return getRuleContext<css3Parser::AttribContext>(0);
}

css3Parser::PseudoContext* css3Parser::NegationArgContext::pseudo()
{
	return getRuleContext<css3Parser::PseudoContext>(0);
}

size_t css3Parser::NegationArgContext::getRuleIndex() const
{
	return css3Parser::RuleNegationArg;
}

void css3Parser::NegationArgContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterNegationArg(this);
}

void css3Parser::NegationArgContext::exitRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitNegationArg(this);
}

css3Parser::NegationArgContext* css3Parser::negationArg()
{
	NegationArgContext* _localctx =
		_tracker.createInstance<NegationArgContext>(_ctx, getState());
	enterRule(_localctx, 54, css3Parser::RuleNegationArg);

	auto onExit = finally([=] { exitRule(); });
	try
	{
		setState(503);
		_errHandler->sync(this);
		switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
			_input, 43, _ctx))
		{
		case 1:
		{
			enterOuterAlt(_localctx, 1);
			setState(497);
			typeSelector();
			break;
		}

		case 2:
		{
			enterOuterAlt(_localctx, 2);
			setState(498);
			universal();
			break;
		}

		case 3:
		{
			enterOuterAlt(_localctx, 3);
			setState(499);
			match(css3Parser::Hash);
			break;
		}

		case 4:
		{
			enterOuterAlt(_localctx, 4);
			setState(500);
			className();
			break;
		}

		case 5:
		{
			enterOuterAlt(_localctx, 5);
			setState(501);
			attrib();
			break;
		}

		case 6:
		{
			enterOuterAlt(_localctx, 6);
			setState(502);
			pseudo();
			break;
		}
		}
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- Operator_Context
//------------------------------------------------------------------

css3Parser::Operator_Context::Operator_Context(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

size_t css3Parser::Operator_Context::getRuleIndex() const
{
	return css3Parser::RuleOperator_;
}

void css3Parser::Operator_Context::copyFrom(Operator_Context* ctx)
{
	ParserRuleContext::copyFrom(ctx);
}

//----------------- BadOperatorContext
//------------------------------------------------------------------

css3Parser::WsContext* css3Parser::BadOperatorContext::ws()
{
	return getRuleContext<css3Parser::WsContext>(0);
}

css3Parser::BadOperatorContext::BadOperatorContext(Operator_Context* ctx)
{
	copyFrom(ctx);
}

void css3Parser::BadOperatorContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterBadOperator(this);
}
void css3Parser::BadOperatorContext::exitRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitBadOperator(this);
}
//----------------- GoodOperatorContext
//------------------------------------------------------------------

css3Parser::WsContext* css3Parser::GoodOperatorContext::ws()
{
	return getRuleContext<css3Parser::WsContext>(0);
}

tree::TerminalNode* css3Parser::GoodOperatorContext::Comma()
{
	return getToken(css3Parser::Comma, 0);
}

tree::TerminalNode* css3Parser::GoodOperatorContext::Space()
{
	return getToken(css3Parser::Space, 0);
}

css3Parser::GoodOperatorContext::GoodOperatorContext(Operator_Context* ctx)
{
	copyFrom(ctx);
}

void css3Parser::GoodOperatorContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterGoodOperator(this);
}
void css3Parser::GoodOperatorContext::exitRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitGoodOperator(this);
}
css3Parser::Operator_Context* css3Parser::operator_()
{
	Operator_Context* _localctx =
		_tracker.createInstance<Operator_Context>(_ctx, getState());
	enterRule(_localctx, 56, css3Parser::RuleOperator_);

	auto onExit = finally([=] { exitRule(); });
	try
	{
		setState(513);
		_errHandler->sync(this);
		switch (_input->LA(1))
		{
		case css3Parser::T__12:
		{
			_localctx = dynamic_cast<Operator_Context*>(
				_tracker.createInstance<css3Parser::GoodOperatorContext>(
					_localctx));
			enterOuterAlt(_localctx, 1);
			setState(505);
			match(css3Parser::T__12);
			setState(506);
			ws();
			break;
		}

		case css3Parser::Comma:
		{
			_localctx = dynamic_cast<Operator_Context*>(
				_tracker.createInstance<css3Parser::GoodOperatorContext>(
					_localctx));
			enterOuterAlt(_localctx, 2);
			setState(507);
			match(css3Parser::Comma);
			setState(508);
			ws();
			break;
		}

		case css3Parser::Space:
		{
			_localctx = dynamic_cast<Operator_Context*>(
				_tracker.createInstance<css3Parser::GoodOperatorContext>(
					_localctx));
			enterOuterAlt(_localctx, 3);
			setState(509);
			match(css3Parser::Space);
			setState(510);
			ws();
			break;
		}

		case css3Parser::T__10:
		{
			_localctx = dynamic_cast<Operator_Context*>(
				_tracker.createInstance<css3Parser::BadOperatorContext>(
					_localctx));
			enterOuterAlt(_localctx, 4);
			setState(511);
			match(css3Parser::T__10);
			setState(512);
			ws();
			break;
		}

		default:
			throw NoViableAltException(this);
		}
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- Property_Context
//------------------------------------------------------------------

css3Parser::Property_Context::Property_Context(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

size_t css3Parser::Property_Context::getRuleIndex() const
{
	return css3Parser::RuleProperty_;
}

void css3Parser::Property_Context::copyFrom(Property_Context* ctx)
{
	ParserRuleContext::copyFrom(ctx);
}

//----------------- BadPropertyContext
//------------------------------------------------------------------

css3Parser::IdentContext* css3Parser::BadPropertyContext::ident()
{
	return getRuleContext<css3Parser::IdentContext>(0);
}

css3Parser::BadPropertyContext::BadPropertyContext(Property_Context* ctx)
{
	copyFrom(ctx);
}

void css3Parser::BadPropertyContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterBadProperty(this);
}
void css3Parser::BadPropertyContext::exitRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitBadProperty(this);
}
//----------------- GoodPropertyContext
//------------------------------------------------------------------

css3Parser::IdentContext* css3Parser::GoodPropertyContext::ident()
{
	return getRuleContext<css3Parser::IdentContext>(0);
}

css3Parser::WsContext* css3Parser::GoodPropertyContext::ws()
{
	return getRuleContext<css3Parser::WsContext>(0);
}

tree::TerminalNode* css3Parser::GoodPropertyContext::Variable()
{
	return getToken(css3Parser::Variable, 0);
}

css3Parser::GoodPropertyContext::GoodPropertyContext(Property_Context* ctx)
{
	copyFrom(ctx);
}

void css3Parser::GoodPropertyContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterGoodProperty(this);
}
void css3Parser::GoodPropertyContext::exitRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitGoodProperty(this);
}
css3Parser::Property_Context* css3Parser::property_()
{
	Property_Context* _localctx =
		_tracker.createInstance<Property_Context>(_ctx, getState());
	enterRule(_localctx, 58, css3Parser::RuleProperty_);

	auto onExit = finally([=] { exitRule(); });
	try
	{
		setState(524);
		_errHandler->sync(this);
		switch (_input->LA(1))
		{
		case css3Parser::MediaOnly:
		case css3Parser::Not:
		case css3Parser::And:
		case css3Parser::Or:
		case css3Parser::From:
		case css3Parser::To:
		case css3Parser::Ident:
		{
			_localctx = dynamic_cast<Property_Context*>(
				_tracker.createInstance<css3Parser::GoodPropertyContext>(
					_localctx));
			enterOuterAlt(_localctx, 1);
			setState(515);
			ident();
			setState(516);
			ws();
			break;
		}

		case css3Parser::Variable:
		{
			_localctx = dynamic_cast<Property_Context*>(
				_tracker.createInstance<css3Parser::GoodPropertyContext>(
					_localctx));
			enterOuterAlt(_localctx, 2);
			setState(518);
			match(css3Parser::Variable);
			setState(519);
			ws();
			break;
		}

		case css3Parser::T__6:
		{
			_localctx = dynamic_cast<Property_Context*>(
				_tracker.createInstance<css3Parser::BadPropertyContext>(
					_localctx));
			enterOuterAlt(_localctx, 3);
			setState(520);
			match(css3Parser::T__6);
			setState(521);
			ident();
			break;
		}

		case css3Parser::T__13:
		{
			_localctx = dynamic_cast<Property_Context*>(
				_tracker.createInstance<css3Parser::BadPropertyContext>(
					_localctx));
			enterOuterAlt(_localctx, 4);
			setState(522);
			match(css3Parser::T__13);
			setState(523);
			ident();
			break;
		}

		default:
			throw NoViableAltException(this);
		}
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- RulesetContext
//------------------------------------------------------------------

css3Parser::RulesetContext::RulesetContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

size_t css3Parser::RulesetContext::getRuleIndex() const
{
	return css3Parser::RuleRuleset;
}

void css3Parser::RulesetContext::copyFrom(RulesetContext* ctx)
{
	ParserRuleContext::copyFrom(ctx);
}

//----------------- UnknownRulesetContext
//------------------------------------------------------------------

std::vector<css3Parser::WsContext*> css3Parser::UnknownRulesetContext::ws()
{
	return getRuleContexts<css3Parser::WsContext>();
}

css3Parser::WsContext* css3Parser::UnknownRulesetContext::ws(size_t i)
{
	return getRuleContext<css3Parser::WsContext>(i);
}

std::vector<css3Parser::Any_Context*> css3Parser::UnknownRulesetContext::any_()
{
	return getRuleContexts<css3Parser::Any_Context>();
}

css3Parser::Any_Context* css3Parser::UnknownRulesetContext::any_(size_t i)
{
	return getRuleContext<css3Parser::Any_Context>(i);
}

css3Parser::DeclarationListContext*
css3Parser::UnknownRulesetContext::declarationList()
{
	return getRuleContext<css3Parser::DeclarationListContext>(0);
}

css3Parser::UnknownRulesetContext::UnknownRulesetContext(RulesetContext* ctx)
{
	copyFrom(ctx);
}

void css3Parser::UnknownRulesetContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterUnknownRuleset(this);
}
void css3Parser::UnknownRulesetContext::exitRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitUnknownRuleset(this);
}
//----------------- KnownRulesetContext
//------------------------------------------------------------------

css3Parser::SelectorGroupContext*
css3Parser::KnownRulesetContext::selectorGroup()
{
	return getRuleContext<css3Parser::SelectorGroupContext>(0);
}

std::vector<css3Parser::WsContext*> css3Parser::KnownRulesetContext::ws()
{
	return getRuleContexts<css3Parser::WsContext>();
}

css3Parser::WsContext* css3Parser::KnownRulesetContext::ws(size_t i)
{
	return getRuleContext<css3Parser::WsContext>(i);
}

css3Parser::DeclarationListContext*
css3Parser::KnownRulesetContext::declarationList()
{
	return getRuleContext<css3Parser::DeclarationListContext>(0);
}

css3Parser::KnownRulesetContext::KnownRulesetContext(RulesetContext* ctx)
{
	copyFrom(ctx);
}

void css3Parser::KnownRulesetContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterKnownRuleset(this);
}
void css3Parser::KnownRulesetContext::exitRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitKnownRuleset(this);
}
css3Parser::RulesetContext* css3Parser::ruleset()
{
	RulesetContext* _localctx =
		_tracker.createInstance<RulesetContext>(_ctx, getState());
	enterRule(_localctx, 60, css3Parser::RuleRuleset);
	size_t _la = 0;

	auto onExit = finally([=] { exitRule(); });
	try
	{
		setState(549);
		_errHandler->sync(this);
		switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
			_input, 49, _ctx))
		{
		case 1:
		{
			_localctx = dynamic_cast<RulesetContext*>(
				_tracker.createInstance<css3Parser::KnownRulesetContext>(
					_localctx));
			enterOuterAlt(_localctx, 1);
			setState(526);
			selectorGroup();
			setState(527);
			match(css3Parser::T__4);
			setState(528);
			ws();
			setState(530);
			_errHandler->sync(this);

			_la = _input->LA(1);
			if ((((_la & ~0x3fULL) == 0) &&
					((1ULL << _la) &
						((1ULL << css3Parser::T__0) |
							(1ULL << css3Parser::T__6) |
							(1ULL << css3Parser::T__13) |
							(1ULL << css3Parser::MediaOnly) |
							(1ULL << css3Parser::Not) |
							(1ULL << css3Parser::And) |
							(1ULL << css3Parser::Or) |
							(1ULL << css3Parser::From) |
							(1ULL << css3Parser::To) |
							(1ULL << css3Parser::Variable) |
							(1ULL << css3Parser::Ident))) != 0))
			{
				setState(529);
				declarationList();
			}
			setState(532);
			match(css3Parser::T__5);
			setState(533);
			ws();
			break;
		}

		case 2:
		{
			_localctx = dynamic_cast<RulesetContext*>(
				_tracker.createInstance<css3Parser::UnknownRulesetContext>(
					_localctx));
			enterOuterAlt(_localctx, 2);
			setState(538);
			_errHandler->sync(this);
			_la = _input->LA(1);
			while ((((_la & ~0x3fULL) == 0) &&
				((1ULL << _la) &
					((1ULL << css3Parser::T__1) | (1ULL << css3Parser::T__2) |
						(1ULL << css3Parser::T__9) |
						(1ULL << css3Parser::Includes) |
						(1ULL << css3Parser::DashMatch) |
						(1ULL << css3Parser::Hash) |
						(1ULL << css3Parser::Percentage) |
						(1ULL << css3Parser::Uri) |
						(1ULL << css3Parser::UnicodeRange) |
						(1ULL << css3Parser::MediaOnly) |
						(1ULL << css3Parser::Not) | (1ULL << css3Parser::And) |
						(1ULL << css3Parser::Dimension) |
						(1ULL << css3Parser::UnknownDimension) |
						(1ULL << css3Parser::Plus) |
						(1ULL << css3Parser::Minus) |
						(1ULL << css3Parser::Number) |
						(1ULL << css3Parser::String_) |
						(1ULL << css3Parser::Or) | (1ULL << css3Parser::From) |
						(1ULL << css3Parser::To) | (1ULL << css3Parser::Ident) |
						(1ULL << css3Parser::Function_))) != 0))
			{
				setState(535);
				any_();
				setState(540);
				_errHandler->sync(this);
				_la = _input->LA(1);
			}
			setState(541);
			match(css3Parser::T__4);
			setState(542);
			ws();
			setState(544);
			_errHandler->sync(this);

			_la = _input->LA(1);
			if ((((_la & ~0x3fULL) == 0) &&
					((1ULL << _la) &
						((1ULL << css3Parser::T__0) |
							(1ULL << css3Parser::T__6) |
							(1ULL << css3Parser::T__13) |
							(1ULL << css3Parser::MediaOnly) |
							(1ULL << css3Parser::Not) |
							(1ULL << css3Parser::And) |
							(1ULL << css3Parser::Or) |
							(1ULL << css3Parser::From) |
							(1ULL << css3Parser::To) |
							(1ULL << css3Parser::Variable) |
							(1ULL << css3Parser::Ident))) != 0))
			{
				setState(543);
				declarationList();
			}
			setState(546);
			match(css3Parser::T__5);
			setState(547);
			ws();
			break;
		}
		}
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- DeclarationListContext
//------------------------------------------------------------------

css3Parser::DeclarationListContext::DeclarationListContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

std::vector<css3Parser::DeclarationContext*>
css3Parser::DeclarationListContext::declaration()
{
	return getRuleContexts<css3Parser::DeclarationContext>();
}

css3Parser::DeclarationContext* css3Parser::DeclarationListContext::declaration(
	size_t i)
{
	return getRuleContext<css3Parser::DeclarationContext>(i);
}

std::vector<css3Parser::WsContext*> css3Parser::DeclarationListContext::ws()
{
	return getRuleContexts<css3Parser::WsContext>();
}

css3Parser::WsContext* css3Parser::DeclarationListContext::ws(size_t i)
{
	return getRuleContext<css3Parser::WsContext>(i);
}

size_t css3Parser::DeclarationListContext::getRuleIndex() const
{
	return css3Parser::RuleDeclarationList;
}

void css3Parser::DeclarationListContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterDeclarationList(this);
}

void css3Parser::DeclarationListContext::exitRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitDeclarationList(this);
}

css3Parser::DeclarationListContext* css3Parser::declarationList()
{
	DeclarationListContext* _localctx =
		_tracker.createInstance<DeclarationListContext>(_ctx, getState());
	enterRule(_localctx, 62, css3Parser::RuleDeclarationList);
	size_t _la = 0;

	auto onExit = finally([=] { exitRule(); });
	try
	{
		size_t alt;
		enterOuterAlt(_localctx, 1);
		setState(555);
		_errHandler->sync(this);
		_la = _input->LA(1);
		while (_la == css3Parser::T__0)
		{
			setState(551);
			match(css3Parser::T__0);
			setState(552);
			ws();
			setState(557);
			_errHandler->sync(this);
			_la = _input->LA(1);
		}
		setState(558);
		declaration();
		setState(559);
		ws();
		setState(567);
		_errHandler->sync(this);
		alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
			_input, 52, _ctx);
		while (alt != 2 && alt != atn::ATN::INVALID_ALT_NUMBER)
		{
			if (alt == 1)
			{
				setState(560);
				match(css3Parser::T__0);
				setState(561);
				ws();
				setState(563);
				_errHandler->sync(this);

				switch (
					getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
						_input, 51, _ctx))
				{
				case 1:
				{
					setState(562);
					declaration();
					break;
				}
				}
			}
			setState(569);
			_errHandler->sync(this);
			alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
				_input, 52, _ctx);
		}
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- DeclarationContext
//------------------------------------------------------------------

css3Parser::DeclarationContext::DeclarationContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

size_t css3Parser::DeclarationContext::getRuleIndex() const
{
	return css3Parser::RuleDeclaration;
}

void css3Parser::DeclarationContext::copyFrom(DeclarationContext* ctx)
{
	ParserRuleContext::copyFrom(ctx);
}

//----------------- UnknownDeclarationContext
//------------------------------------------------------------------

css3Parser::Property_Context* css3Parser::UnknownDeclarationContext::property_()
{
	return getRuleContext<css3Parser::Property_Context>(0);
}

css3Parser::WsContext* css3Parser::UnknownDeclarationContext::ws()
{
	return getRuleContext<css3Parser::WsContext>(0);
}

css3Parser::ValueContext* css3Parser::UnknownDeclarationContext::value()
{
	return getRuleContext<css3Parser::ValueContext>(0);
}

css3Parser::UnknownDeclarationContext::UnknownDeclarationContext(
	DeclarationContext* ctx)
{
	copyFrom(ctx);
}

void css3Parser::UnknownDeclarationContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterUnknownDeclaration(this);
}
void css3Parser::UnknownDeclarationContext::exitRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitUnknownDeclaration(this);
}
//----------------- KnownDeclarationContext
//------------------------------------------------------------------

css3Parser::Property_Context* css3Parser::KnownDeclarationContext::property_()
{
	return getRuleContext<css3Parser::Property_Context>(0);
}

css3Parser::WsContext* css3Parser::KnownDeclarationContext::ws()
{
	return getRuleContext<css3Parser::WsContext>(0);
}

css3Parser::ExprContext* css3Parser::KnownDeclarationContext::expr()
{
	return getRuleContext<css3Parser::ExprContext>(0);
}

css3Parser::PrioContext* css3Parser::KnownDeclarationContext::prio()
{
	return getRuleContext<css3Parser::PrioContext>(0);
}

css3Parser::KnownDeclarationContext::KnownDeclarationContext(
	DeclarationContext* ctx)
{
	copyFrom(ctx);
}

void css3Parser::KnownDeclarationContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterKnownDeclaration(this);
}
void css3Parser::KnownDeclarationContext::exitRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitKnownDeclaration(this);
}
css3Parser::DeclarationContext* css3Parser::declaration()
{
	DeclarationContext* _localctx =
		_tracker.createInstance<DeclarationContext>(_ctx, getState());
	enterRule(_localctx, 64, css3Parser::RuleDeclaration);
	size_t _la = 0;

	auto onExit = finally([=] { exitRule(); });
	try
	{
		setState(582);
		_errHandler->sync(this);
		switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
			_input, 54, _ctx))
		{
		case 1:
		{
			_localctx = dynamic_cast<DeclarationContext*>(
				_tracker.createInstance<css3Parser::KnownDeclarationContext>(
					_localctx));
			enterOuterAlt(_localctx, 1);
			setState(570);
			property_();
			setState(571);
			match(css3Parser::T__2);
			setState(572);
			ws();
			setState(573);
			expr();
			setState(575);
			_errHandler->sync(this);

			_la = _input->LA(1);
			if (_la == css3Parser::Important)
			{
				setState(574);
				prio();
			}
			break;
		}

		case 2:
		{
			_localctx = dynamic_cast<DeclarationContext*>(
				_tracker.createInstance<css3Parser::UnknownDeclarationContext>(
					_localctx));
			enterOuterAlt(_localctx, 2);
			setState(577);
			property_();
			setState(578);
			match(css3Parser::T__2);
			setState(579);
			ws();
			setState(580);
			value();
			break;
		}
		}
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- PrioContext
//------------------------------------------------------------------

css3Parser::PrioContext::PrioContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

tree::TerminalNode* css3Parser::PrioContext::Important()
{
	return getToken(css3Parser::Important, 0);
}

css3Parser::WsContext* css3Parser::PrioContext::ws()
{
	return getRuleContext<css3Parser::WsContext>(0);
}

size_t css3Parser::PrioContext::getRuleIndex() const
{
	return css3Parser::RulePrio;
}

void css3Parser::PrioContext::enterRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterPrio(this);
}

void css3Parser::PrioContext::exitRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitPrio(this);
}

css3Parser::PrioContext* css3Parser::prio()
{
	PrioContext* _localctx =
		_tracker.createInstance<PrioContext>(_ctx, getState());
	enterRule(_localctx, 66, css3Parser::RulePrio);

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(584);
		match(css3Parser::Important);
		setState(585);
		ws();
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- ValueContext
//------------------------------------------------------------------

css3Parser::ValueContext::ValueContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

std::vector<css3Parser::Any_Context*> css3Parser::ValueContext::any_()
{
	return getRuleContexts<css3Parser::Any_Context>();
}

css3Parser::Any_Context* css3Parser::ValueContext::any_(size_t i)
{
	return getRuleContext<css3Parser::Any_Context>(i);
}

std::vector<css3Parser::BlockContext*> css3Parser::ValueContext::block()
{
	return getRuleContexts<css3Parser::BlockContext>();
}

css3Parser::BlockContext* css3Parser::ValueContext::block(size_t i)
{
	return getRuleContext<css3Parser::BlockContext>(i);
}

std::vector<css3Parser::AtKeywordContext*> css3Parser::ValueContext::atKeyword()
{
	return getRuleContexts<css3Parser::AtKeywordContext>();
}

css3Parser::AtKeywordContext* css3Parser::ValueContext::atKeyword(size_t i)
{
	return getRuleContext<css3Parser::AtKeywordContext>(i);
}

std::vector<css3Parser::WsContext*> css3Parser::ValueContext::ws()
{
	return getRuleContexts<css3Parser::WsContext>();
}

css3Parser::WsContext* css3Parser::ValueContext::ws(size_t i)
{
	return getRuleContext<css3Parser::WsContext>(i);
}

size_t css3Parser::ValueContext::getRuleIndex() const
{
	return css3Parser::RuleValue;
}

void css3Parser::ValueContext::enterRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterValue(this);
}

void css3Parser::ValueContext::exitRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitValue(this);
}

css3Parser::ValueContext* css3Parser::value()
{
	ValueContext* _localctx =
		_tracker.createInstance<ValueContext>(_ctx, getState());
	enterRule(_localctx, 68, css3Parser::RuleValue);

	auto onExit = finally([=] { exitRule(); });
	try
	{
		size_t alt;
		enterOuterAlt(_localctx, 1);
		setState(592);
		_errHandler->sync(this);
		alt = 1;
		do
		{
			switch (alt)
			{
			case 1:
			{
				setState(592);
				_errHandler->sync(this);
				switch (_input->LA(1))
				{
				case css3Parser::T__1:
				case css3Parser::T__2:
				case css3Parser::T__9:
				case css3Parser::Includes:
				case css3Parser::DashMatch:
				case css3Parser::Hash:
				case css3Parser::Percentage:
				case css3Parser::Uri:
				case css3Parser::UnicodeRange:
				case css3Parser::MediaOnly:
				case css3Parser::Not:
				case css3Parser::And:
				case css3Parser::Dimension:
				case css3Parser::UnknownDimension:
				case css3Parser::Plus:
				case css3Parser::Minus:
				case css3Parser::Number:
				case css3Parser::String_:
				case css3Parser::Or:
				case css3Parser::From:
				case css3Parser::To:
				case css3Parser::Ident:
				case css3Parser::Function_:
				{
					setState(587);
					any_();
					break;
				}

				case css3Parser::T__4:
				{
					setState(588);
					block();
					break;
				}

				case css3Parser::T__14:
				{
					setState(589);
					atKeyword();
					setState(590);
					ws();
					break;
				}

				default:
					throw NoViableAltException(this);
				}
				break;
			}

			default:
				throw NoViableAltException(this);
			}
			setState(594);
			_errHandler->sync(this);
			alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
				_input, 56, _ctx);
		} while (alt != 2 && alt != atn::ATN::INVALID_ALT_NUMBER);
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- ExprContext
//------------------------------------------------------------------

css3Parser::ExprContext::ExprContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

std::vector<css3Parser::TermContext*> css3Parser::ExprContext::term()
{
	return getRuleContexts<css3Parser::TermContext>();
}

css3Parser::TermContext* css3Parser::ExprContext::term(size_t i)
{
	return getRuleContext<css3Parser::TermContext>(i);
}

std::vector<css3Parser::Operator_Context*> css3Parser::ExprContext::operator_()
{
	return getRuleContexts<css3Parser::Operator_Context>();
}

css3Parser::Operator_Context* css3Parser::ExprContext::operator_(size_t i)
{
	return getRuleContext<css3Parser::Operator_Context>(i);
}

size_t css3Parser::ExprContext::getRuleIndex() const
{
	return css3Parser::RuleExpr;
}

void css3Parser::ExprContext::enterRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterExpr(this);
}

void css3Parser::ExprContext::exitRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitExpr(this);
}

css3Parser::ExprContext* css3Parser::expr()
{
	ExprContext* _localctx =
		_tracker.createInstance<ExprContext>(_ctx, getState());
	enterRule(_localctx, 70, css3Parser::RuleExpr);
	size_t _la = 0;

	auto onExit = finally([=] { exitRule(); });
	try
	{
		size_t alt;
		enterOuterAlt(_localctx, 1);
		setState(596);
		term();
		setState(603);
		_errHandler->sync(this);
		alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
			_input, 58, _ctx);
		while (alt != 2 && alt != atn::ATN::INVALID_ALT_NUMBER)
		{
			if (alt == 1)
			{
				setState(598);
				_errHandler->sync(this);

				_la = _input->LA(1);
				if ((((_la & ~0x3fULL) == 0) &&
						((1ULL << _la) &
							((1ULL << css3Parser::T__10) |
								(1ULL << css3Parser::T__12) |
								(1ULL << css3Parser::Space) |
								(1ULL << css3Parser::Comma))) != 0))
				{
					setState(597);
					operator_();
				}
				setState(600);
				term();
			}
			setState(605);
			_errHandler->sync(this);
			alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
				_input, 58, _ctx);
		}
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- TermContext
//------------------------------------------------------------------

css3Parser::TermContext::TermContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

size_t css3Parser::TermContext::getRuleIndex() const
{
	return css3Parser::RuleTerm;
}

void css3Parser::TermContext::copyFrom(TermContext* ctx)
{
	ParserRuleContext::copyFrom(ctx);
}

//----------------- BadTermContext
//------------------------------------------------------------------

css3Parser::DxImageTransformContext*
css3Parser::BadTermContext::dxImageTransform()
{
	return getRuleContext<css3Parser::DxImageTransformContext>(0);
}

css3Parser::BadTermContext::BadTermContext(TermContext* ctx)
{
	copyFrom(ctx);
}

void css3Parser::BadTermContext::enterRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterBadTerm(this);
}
void css3Parser::BadTermContext::exitRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitBadTerm(this);
}
//----------------- KnownTermContext
//------------------------------------------------------------------

css3Parser::NumberContext* css3Parser::KnownTermContext::number()
{
	return getRuleContext<css3Parser::NumberContext>(0);
}

css3Parser::WsContext* css3Parser::KnownTermContext::ws()
{
	return getRuleContext<css3Parser::WsContext>(0);
}

css3Parser::PercentageContext* css3Parser::KnownTermContext::percentage()
{
	return getRuleContext<css3Parser::PercentageContext>(0);
}

css3Parser::DimensionContext* css3Parser::KnownTermContext::dimension()
{
	return getRuleContext<css3Parser::DimensionContext>(0);
}

tree::TerminalNode* css3Parser::KnownTermContext::String_()
{
	return getToken(css3Parser::String_, 0);
}

tree::TerminalNode* css3Parser::KnownTermContext::UnicodeRange()
{
	return getToken(css3Parser::UnicodeRange, 0);
}

css3Parser::IdentContext* css3Parser::KnownTermContext::ident()
{
	return getRuleContext<css3Parser::IdentContext>(0);
}

css3Parser::Var_Context* css3Parser::KnownTermContext::var_()
{
	return getRuleContext<css3Parser::Var_Context>(0);
}

tree::TerminalNode* css3Parser::KnownTermContext::Uri()
{
	return getToken(css3Parser::Uri, 0);
}

css3Parser::HexcolorContext* css3Parser::KnownTermContext::hexcolor()
{
	return getRuleContext<css3Parser::HexcolorContext>(0);
}

css3Parser::CalcContext* css3Parser::KnownTermContext::calc()
{
	return getRuleContext<css3Parser::CalcContext>(0);
}

css3Parser::Function_Context* css3Parser::KnownTermContext::function_()
{
	return getRuleContext<css3Parser::Function_Context>(0);
}

css3Parser::KnownTermContext::KnownTermContext(TermContext* ctx)
{
	copyFrom(ctx);
}

void css3Parser::KnownTermContext::enterRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterKnownTerm(this);
}
void css3Parser::KnownTermContext::exitRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitKnownTerm(this);
}
//----------------- UnknownTermContext
//------------------------------------------------------------------

css3Parser::UnknownDimensionContext*
css3Parser::UnknownTermContext::unknownDimension()
{
	return getRuleContext<css3Parser::UnknownDimensionContext>(0);
}

css3Parser::WsContext* css3Parser::UnknownTermContext::ws()
{
	return getRuleContext<css3Parser::WsContext>(0);
}

css3Parser::UnknownTermContext::UnknownTermContext(TermContext* ctx)
{
	copyFrom(ctx);
}

void css3Parser::UnknownTermContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterUnknownTerm(this);
}
void css3Parser::UnknownTermContext::exitRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitUnknownTerm(this);
}
css3Parser::TermContext* css3Parser::term()
{
	TermContext* _localctx =
		_tracker.createInstance<TermContext>(_ctx, getState());
	enterRule(_localctx, 72, css3Parser::RuleTerm);

	auto onExit = finally([=] { exitRule(); });
	try
	{
		setState(632);
		_errHandler->sync(this);
		switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
			_input, 59, _ctx))
		{
		case 1:
		{
			_localctx = dynamic_cast<TermContext*>(
				_tracker.createInstance<css3Parser::KnownTermContext>(
					_localctx));
			enterOuterAlt(_localctx, 1);
			setState(606);
			number();
			setState(607);
			ws();
			break;
		}

		case 2:
		{
			_localctx = dynamic_cast<TermContext*>(
				_tracker.createInstance<css3Parser::KnownTermContext>(
					_localctx));
			enterOuterAlt(_localctx, 2);
			setState(609);
			percentage();
			setState(610);
			ws();
			break;
		}

		case 3:
		{
			_localctx = dynamic_cast<TermContext*>(
				_tracker.createInstance<css3Parser::KnownTermContext>(
					_localctx));
			enterOuterAlt(_localctx, 3);
			setState(612);
			dimension();
			setState(613);
			ws();
			break;
		}

		case 4:
		{
			_localctx = dynamic_cast<TermContext*>(
				_tracker.createInstance<css3Parser::KnownTermContext>(
					_localctx));
			enterOuterAlt(_localctx, 4);
			setState(615);
			match(css3Parser::String_);
			setState(616);
			ws();
			break;
		}

		case 5:
		{
			_localctx = dynamic_cast<TermContext*>(
				_tracker.createInstance<css3Parser::KnownTermContext>(
					_localctx));
			enterOuterAlt(_localctx, 5);
			setState(617);
			match(css3Parser::UnicodeRange);
			setState(618);
			ws();
			break;
		}

		case 6:
		{
			_localctx = dynamic_cast<TermContext*>(
				_tracker.createInstance<css3Parser::KnownTermContext>(
					_localctx));
			enterOuterAlt(_localctx, 6);
			setState(619);
			ident();
			setState(620);
			ws();
			break;
		}

		case 7:
		{
			_localctx = dynamic_cast<TermContext*>(
				_tracker.createInstance<css3Parser::KnownTermContext>(
					_localctx));
			enterOuterAlt(_localctx, 7);
			setState(622);
			var_();
			break;
		}

		case 8:
		{
			_localctx = dynamic_cast<TermContext*>(
				_tracker.createInstance<css3Parser::KnownTermContext>(
					_localctx));
			enterOuterAlt(_localctx, 8);
			setState(623);
			match(css3Parser::Uri);
			setState(624);
			ws();
			break;
		}

		case 9:
		{
			_localctx = dynamic_cast<TermContext*>(
				_tracker.createInstance<css3Parser::KnownTermContext>(
					_localctx));
			enterOuterAlt(_localctx, 9);
			setState(625);
			hexcolor();
			break;
		}

		case 10:
		{
			_localctx = dynamic_cast<TermContext*>(
				_tracker.createInstance<css3Parser::KnownTermContext>(
					_localctx));
			enterOuterAlt(_localctx, 10);
			setState(626);
			calc();
			break;
		}

		case 11:
		{
			_localctx = dynamic_cast<TermContext*>(
				_tracker.createInstance<css3Parser::KnownTermContext>(
					_localctx));
			enterOuterAlt(_localctx, 11);
			setState(627);
			function_();
			break;
		}

		case 12:
		{
			_localctx = dynamic_cast<TermContext*>(
				_tracker.createInstance<css3Parser::UnknownTermContext>(
					_localctx));
			enterOuterAlt(_localctx, 12);
			setState(628);
			unknownDimension();
			setState(629);
			ws();
			break;
		}

		case 13:
		{
			_localctx = dynamic_cast<TermContext*>(
				_tracker.createInstance<css3Parser::BadTermContext>(_localctx));
			enterOuterAlt(_localctx, 13);
			setState(631);
			dxImageTransform();
			break;
		}
		}
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- Function_Context
//------------------------------------------------------------------

css3Parser::Function_Context::Function_Context(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

tree::TerminalNode* css3Parser::Function_Context::Function_()
{
	return getToken(css3Parser::Function_, 0);
}

std::vector<css3Parser::WsContext*> css3Parser::Function_Context::ws()
{
	return getRuleContexts<css3Parser::WsContext>();
}

css3Parser::WsContext* css3Parser::Function_Context::ws(size_t i)
{
	return getRuleContext<css3Parser::WsContext>(i);
}

css3Parser::ExprContext* css3Parser::Function_Context::expr()
{
	return getRuleContext<css3Parser::ExprContext>(0);
}

size_t css3Parser::Function_Context::getRuleIndex() const
{
	return css3Parser::RuleFunction_;
}

void css3Parser::Function_Context::enterRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterFunction_(this);
}

void css3Parser::Function_Context::exitRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitFunction_(this);
}

css3Parser::Function_Context* css3Parser::function_()
{
	Function_Context* _localctx =
		_tracker.createInstance<Function_Context>(_ctx, getState());
	enterRule(_localctx, 74, css3Parser::RuleFunction_);

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(634);
		match(css3Parser::Function_);
		setState(635);
		ws();
		setState(636);
		expr();
		setState(637);
		match(css3Parser::T__3);
		setState(638);
		ws();
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- DxImageTransformContext
//------------------------------------------------------------------

css3Parser::DxImageTransformContext::DxImageTransformContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

tree::TerminalNode* css3Parser::DxImageTransformContext::DxImageTransform()
{
	return getToken(css3Parser::DxImageTransform, 0);
}

std::vector<css3Parser::WsContext*> css3Parser::DxImageTransformContext::ws()
{
	return getRuleContexts<css3Parser::WsContext>();
}

css3Parser::WsContext* css3Parser::DxImageTransformContext::ws(size_t i)
{
	return getRuleContext<css3Parser::WsContext>(i);
}

css3Parser::ExprContext* css3Parser::DxImageTransformContext::expr()
{
	return getRuleContext<css3Parser::ExprContext>(0);
}

size_t css3Parser::DxImageTransformContext::getRuleIndex() const
{
	return css3Parser::RuleDxImageTransform;
}

void css3Parser::DxImageTransformContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterDxImageTransform(this);
}

void css3Parser::DxImageTransformContext::exitRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitDxImageTransform(this);
}

css3Parser::DxImageTransformContext* css3Parser::dxImageTransform()
{
	DxImageTransformContext* _localctx =
		_tracker.createInstance<DxImageTransformContext>(_ctx, getState());
	enterRule(_localctx, 76, css3Parser::RuleDxImageTransform);

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(640);
		match(css3Parser::DxImageTransform);
		setState(641);
		ws();
		setState(642);
		expr();
		setState(643);
		match(css3Parser::T__3);
		setState(644);
		ws();
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- HexcolorContext
//------------------------------------------------------------------

css3Parser::HexcolorContext::HexcolorContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

tree::TerminalNode* css3Parser::HexcolorContext::Hash()
{
	return getToken(css3Parser::Hash, 0);
}

css3Parser::WsContext* css3Parser::HexcolorContext::ws()
{
	return getRuleContext<css3Parser::WsContext>(0);
}

size_t css3Parser::HexcolorContext::getRuleIndex() const
{
	return css3Parser::RuleHexcolor;
}

void css3Parser::HexcolorContext::enterRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterHexcolor(this);
}

void css3Parser::HexcolorContext::exitRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitHexcolor(this);
}

css3Parser::HexcolorContext* css3Parser::hexcolor()
{
	HexcolorContext* _localctx =
		_tracker.createInstance<HexcolorContext>(_ctx, getState());
	enterRule(_localctx, 78, css3Parser::RuleHexcolor);

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(646);
		match(css3Parser::Hash);
		setState(647);
		ws();
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- NumberContext
//------------------------------------------------------------------

css3Parser::NumberContext::NumberContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

tree::TerminalNode* css3Parser::NumberContext::Number()
{
	return getToken(css3Parser::Number, 0);
}

tree::TerminalNode* css3Parser::NumberContext::Plus()
{
	return getToken(css3Parser::Plus, 0);
}

tree::TerminalNode* css3Parser::NumberContext::Minus()
{
	return getToken(css3Parser::Minus, 0);
}

size_t css3Parser::NumberContext::getRuleIndex() const
{
	return css3Parser::RuleNumber;
}

void css3Parser::NumberContext::enterRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterNumber(this);
}

void css3Parser::NumberContext::exitRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitNumber(this);
}

css3Parser::NumberContext* css3Parser::number()
{
	NumberContext* _localctx =
		_tracker.createInstance<NumberContext>(_ctx, getState());
	enterRule(_localctx, 80, css3Parser::RuleNumber);
	size_t _la = 0;

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(650);
		_errHandler->sync(this);

		_la = _input->LA(1);
		if (_la == css3Parser::Plus

			|| _la == css3Parser::Minus)
		{
			setState(649);
			_la = _input->LA(1);
			if (!(_la == css3Parser::Plus

					|| _la == css3Parser::Minus))
			{
				_errHandler->recoverInline(this);
			}
			else
			{
				_errHandler->reportMatch(this);
				consume();
			}
		}
		setState(652);
		match(css3Parser::Number);
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- PercentageContext
//------------------------------------------------------------------

css3Parser::PercentageContext::PercentageContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

tree::TerminalNode* css3Parser::PercentageContext::Percentage()
{
	return getToken(css3Parser::Percentage, 0);
}

tree::TerminalNode* css3Parser::PercentageContext::Plus()
{
	return getToken(css3Parser::Plus, 0);
}

tree::TerminalNode* css3Parser::PercentageContext::Minus()
{
	return getToken(css3Parser::Minus, 0);
}

size_t css3Parser::PercentageContext::getRuleIndex() const
{
	return css3Parser::RulePercentage;
}

void css3Parser::PercentageContext::enterRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterPercentage(this);
}

void css3Parser::PercentageContext::exitRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitPercentage(this);
}

css3Parser::PercentageContext* css3Parser::percentage()
{
	PercentageContext* _localctx =
		_tracker.createInstance<PercentageContext>(_ctx, getState());
	enterRule(_localctx, 82, css3Parser::RulePercentage);
	size_t _la = 0;

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(655);
		_errHandler->sync(this);

		_la = _input->LA(1);
		if (_la == css3Parser::Plus

			|| _la == css3Parser::Minus)
		{
			setState(654);
			_la = _input->LA(1);
			if (!(_la == css3Parser::Plus

					|| _la == css3Parser::Minus))
			{
				_errHandler->recoverInline(this);
			}
			else
			{
				_errHandler->reportMatch(this);
				consume();
			}
		}
		setState(657);
		match(css3Parser::Percentage);
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- DimensionContext
//------------------------------------------------------------------

css3Parser::DimensionContext::DimensionContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

tree::TerminalNode* css3Parser::DimensionContext::Dimension()
{
	return getToken(css3Parser::Dimension, 0);
}

tree::TerminalNode* css3Parser::DimensionContext::Plus()
{
	return getToken(css3Parser::Plus, 0);
}

tree::TerminalNode* css3Parser::DimensionContext::Minus()
{
	return getToken(css3Parser::Minus, 0);
}

size_t css3Parser::DimensionContext::getRuleIndex() const
{
	return css3Parser::RuleDimension;
}

void css3Parser::DimensionContext::enterRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterDimension(this);
}

void css3Parser::DimensionContext::exitRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitDimension(this);
}

css3Parser::DimensionContext* css3Parser::dimension()
{
	DimensionContext* _localctx =
		_tracker.createInstance<DimensionContext>(_ctx, getState());
	enterRule(_localctx, 84, css3Parser::RuleDimension);
	size_t _la = 0;

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(660);
		_errHandler->sync(this);

		_la = _input->LA(1);
		if (_la == css3Parser::Plus

			|| _la == css3Parser::Minus)
		{
			setState(659);
			_la = _input->LA(1);
			if (!(_la == css3Parser::Plus

					|| _la == css3Parser::Minus))
			{
				_errHandler->recoverInline(this);
			}
			else
			{
				_errHandler->reportMatch(this);
				consume();
			}
		}
		setState(662);
		match(css3Parser::Dimension);
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- UnknownDimensionContext
//------------------------------------------------------------------

css3Parser::UnknownDimensionContext::UnknownDimensionContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

tree::TerminalNode* css3Parser::UnknownDimensionContext::UnknownDimension()
{
	return getToken(css3Parser::UnknownDimension, 0);
}

tree::TerminalNode* css3Parser::UnknownDimensionContext::Plus()
{
	return getToken(css3Parser::Plus, 0);
}

tree::TerminalNode* css3Parser::UnknownDimensionContext::Minus()
{
	return getToken(css3Parser::Minus, 0);
}

size_t css3Parser::UnknownDimensionContext::getRuleIndex() const
{
	return css3Parser::RuleUnknownDimension;
}

void css3Parser::UnknownDimensionContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterUnknownDimension(this);
}

void css3Parser::UnknownDimensionContext::exitRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitUnknownDimension(this);
}

css3Parser::UnknownDimensionContext* css3Parser::unknownDimension()
{
	UnknownDimensionContext* _localctx =
		_tracker.createInstance<UnknownDimensionContext>(_ctx, getState());
	enterRule(_localctx, 86, css3Parser::RuleUnknownDimension);
	size_t _la = 0;

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(665);
		_errHandler->sync(this);

		_la = _input->LA(1);
		if (_la == css3Parser::Plus

			|| _la == css3Parser::Minus)
		{
			setState(664);
			_la = _input->LA(1);
			if (!(_la == css3Parser::Plus

					|| _la == css3Parser::Minus))
			{
				_errHandler->recoverInline(this);
			}
			else
			{
				_errHandler->reportMatch(this);
				consume();
			}
		}
		setState(667);
		match(css3Parser::UnknownDimension);
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- Any_Context
//------------------------------------------------------------------

css3Parser::Any_Context::Any_Context(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

css3Parser::IdentContext* css3Parser::Any_Context::ident()
{
	return getRuleContext<css3Parser::IdentContext>(0);
}

std::vector<css3Parser::WsContext*> css3Parser::Any_Context::ws()
{
	return getRuleContexts<css3Parser::WsContext>();
}

css3Parser::WsContext* css3Parser::Any_Context::ws(size_t i)
{
	return getRuleContext<css3Parser::WsContext>(i);
}

css3Parser::NumberContext* css3Parser::Any_Context::number()
{
	return getRuleContext<css3Parser::NumberContext>(0);
}

css3Parser::PercentageContext* css3Parser::Any_Context::percentage()
{
	return getRuleContext<css3Parser::PercentageContext>(0);
}

css3Parser::DimensionContext* css3Parser::Any_Context::dimension()
{
	return getRuleContext<css3Parser::DimensionContext>(0);
}

css3Parser::UnknownDimensionContext* css3Parser::Any_Context::unknownDimension()
{
	return getRuleContext<css3Parser::UnknownDimensionContext>(0);
}

tree::TerminalNode* css3Parser::Any_Context::String_()
{
	return getToken(css3Parser::String_, 0);
}

tree::TerminalNode* css3Parser::Any_Context::Uri()
{
	return getToken(css3Parser::Uri, 0);
}

tree::TerminalNode* css3Parser::Any_Context::Hash()
{
	return getToken(css3Parser::Hash, 0);
}

tree::TerminalNode* css3Parser::Any_Context::UnicodeRange()
{
	return getToken(css3Parser::UnicodeRange, 0);
}

tree::TerminalNode* css3Parser::Any_Context::Includes()
{
	return getToken(css3Parser::Includes, 0);
}

tree::TerminalNode* css3Parser::Any_Context::DashMatch()
{
	return getToken(css3Parser::DashMatch, 0);
}

tree::TerminalNode* css3Parser::Any_Context::Function_()
{
	return getToken(css3Parser::Function_, 0);
}

std::vector<css3Parser::Any_Context*> css3Parser::Any_Context::any_()
{
	return getRuleContexts<css3Parser::Any_Context>();
}

css3Parser::Any_Context* css3Parser::Any_Context::any_(size_t i)
{
	return getRuleContext<css3Parser::Any_Context>(i);
}

std::vector<css3Parser::UnusedContext*> css3Parser::Any_Context::unused()
{
	return getRuleContexts<css3Parser::UnusedContext>();
}

css3Parser::UnusedContext* css3Parser::Any_Context::unused(size_t i)
{
	return getRuleContext<css3Parser::UnusedContext>(i);
}

size_t css3Parser::Any_Context::getRuleIndex() const
{
	return css3Parser::RuleAny_;
}

void css3Parser::Any_Context::enterRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterAny_(this);
}

void css3Parser::Any_Context::exitRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitAny_(this);
}

css3Parser::Any_Context* css3Parser::any_()
{
	Any_Context* _localctx =
		_tracker.createInstance<Any_Context>(_ctx, getState());
	enterRule(_localctx, 88, css3Parser::RuleAny_);
	size_t _la = 0;

	auto onExit = finally([=] { exitRule(); });
	try
	{
		setState(734);
		_errHandler->sync(this);
		switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
			_input, 70, _ctx))
		{
		case 1:
		{
			enterOuterAlt(_localctx, 1);
			setState(669);
			ident();
			setState(670);
			ws();
			break;
		}

		case 2:
		{
			enterOuterAlt(_localctx, 2);
			setState(672);
			number();
			setState(673);
			ws();
			break;
		}

		case 3:
		{
			enterOuterAlt(_localctx, 3);
			setState(675);
			percentage();
			setState(676);
			ws();
			break;
		}

		case 4:
		{
			enterOuterAlt(_localctx, 4);
			setState(678);
			dimension();
			setState(679);
			ws();
			break;
		}

		case 5:
		{
			enterOuterAlt(_localctx, 5);
			setState(681);
			unknownDimension();
			setState(682);
			ws();
			break;
		}

		case 6:
		{
			enterOuterAlt(_localctx, 6);
			setState(684);
			match(css3Parser::String_);
			setState(685);
			ws();
			break;
		}

		case 7:
		{
			enterOuterAlt(_localctx, 7);
			setState(686);
			match(css3Parser::Uri);
			setState(687);
			ws();
			break;
		}

		case 8:
		{
			enterOuterAlt(_localctx, 8);
			setState(688);
			match(css3Parser::Hash);
			setState(689);
			ws();
			break;
		}

		case 9:
		{
			enterOuterAlt(_localctx, 9);
			setState(690);
			match(css3Parser::UnicodeRange);
			setState(691);
			ws();
			break;
		}

		case 10:
		{
			enterOuterAlt(_localctx, 10);
			setState(692);
			match(css3Parser::Includes);
			setState(693);
			ws();
			break;
		}

		case 11:
		{
			enterOuterAlt(_localctx, 11);
			setState(694);
			match(css3Parser::DashMatch);
			setState(695);
			ws();
			break;
		}

		case 12:
		{
			enterOuterAlt(_localctx, 12);
			setState(696);
			match(css3Parser::T__2);
			setState(697);
			ws();
			break;
		}

		case 13:
		{
			enterOuterAlt(_localctx, 13);
			setState(698);
			match(css3Parser::Function_);
			setState(699);
			ws();
			setState(704);
			_errHandler->sync(this);
			_la = _input->LA(1);
			while ((((_la & ~0x3fULL) == 0) &&
				((1ULL << _la) &
					((1ULL << css3Parser::T__0) | (1ULL << css3Parser::T__1) |
						(1ULL << css3Parser::T__2) |
						(1ULL << css3Parser::T__4) |
						(1ULL << css3Parser::T__9) |
						(1ULL << css3Parser::T__14) |
						(1ULL << css3Parser::Cdo) | (1ULL << css3Parser::Cdc) |
						(1ULL << css3Parser::Includes) |
						(1ULL << css3Parser::DashMatch) |
						(1ULL << css3Parser::Hash) |
						(1ULL << css3Parser::Percentage) |
						(1ULL << css3Parser::Uri) |
						(1ULL << css3Parser::UnicodeRange) |
						(1ULL << css3Parser::MediaOnly) |
						(1ULL << css3Parser::Not) | (1ULL << css3Parser::And) |
						(1ULL << css3Parser::Dimension) |
						(1ULL << css3Parser::UnknownDimension) |
						(1ULL << css3Parser::Plus) |
						(1ULL << css3Parser::Minus) |
						(1ULL << css3Parser::Number) |
						(1ULL << css3Parser::String_) |
						(1ULL << css3Parser::Or) | (1ULL << css3Parser::From) |
						(1ULL << css3Parser::To) | (1ULL << css3Parser::Ident) |
						(1ULL << css3Parser::Function_))) != 0))
			{
				setState(702);
				_errHandler->sync(this);
				switch (_input->LA(1))
				{
				case css3Parser::T__1:
				case css3Parser::T__2:
				case css3Parser::T__9:
				case css3Parser::Includes:
				case css3Parser::DashMatch:
				case css3Parser::Hash:
				case css3Parser::Percentage:
				case css3Parser::Uri:
				case css3Parser::UnicodeRange:
				case css3Parser::MediaOnly:
				case css3Parser::Not:
				case css3Parser::And:
				case css3Parser::Dimension:
				case css3Parser::UnknownDimension:
				case css3Parser::Plus:
				case css3Parser::Minus:
				case css3Parser::Number:
				case css3Parser::String_:
				case css3Parser::Or:
				case css3Parser::From:
				case css3Parser::To:
				case css3Parser::Ident:
				case css3Parser::Function_:
				{
					setState(700);
					any_();
					break;
				}

				case css3Parser::T__0:
				case css3Parser::T__4:
				case css3Parser::T__14:
				case css3Parser::Cdo:
				case css3Parser::Cdc:
				{
					setState(701);
					unused();
					break;
				}

				default:
					throw NoViableAltException(this);
				}
				setState(706);
				_errHandler->sync(this);
				_la = _input->LA(1);
			}
			setState(707);
			match(css3Parser::T__3);
			setState(708);
			ws();
			break;
		}

		case 14:
		{
			enterOuterAlt(_localctx, 14);
			setState(710);
			match(css3Parser::T__1);
			setState(711);
			ws();
			setState(716);
			_errHandler->sync(this);
			_la = _input->LA(1);
			while ((((_la & ~0x3fULL) == 0) &&
				((1ULL << _la) &
					((1ULL << css3Parser::T__0) | (1ULL << css3Parser::T__1) |
						(1ULL << css3Parser::T__2) |
						(1ULL << css3Parser::T__4) |
						(1ULL << css3Parser::T__9) |
						(1ULL << css3Parser::T__14) |
						(1ULL << css3Parser::Cdo) | (1ULL << css3Parser::Cdc) |
						(1ULL << css3Parser::Includes) |
						(1ULL << css3Parser::DashMatch) |
						(1ULL << css3Parser::Hash) |
						(1ULL << css3Parser::Percentage) |
						(1ULL << css3Parser::Uri) |
						(1ULL << css3Parser::UnicodeRange) |
						(1ULL << css3Parser::MediaOnly) |
						(1ULL << css3Parser::Not) | (1ULL << css3Parser::And) |
						(1ULL << css3Parser::Dimension) |
						(1ULL << css3Parser::UnknownDimension) |
						(1ULL << css3Parser::Plus) |
						(1ULL << css3Parser::Minus) |
						(1ULL << css3Parser::Number) |
						(1ULL << css3Parser::String_) |
						(1ULL << css3Parser::Or) | (1ULL << css3Parser::From) |
						(1ULL << css3Parser::To) | (1ULL << css3Parser::Ident) |
						(1ULL << css3Parser::Function_))) != 0))
			{
				setState(714);
				_errHandler->sync(this);
				switch (_input->LA(1))
				{
				case css3Parser::T__1:
				case css3Parser::T__2:
				case css3Parser::T__9:
				case css3Parser::Includes:
				case css3Parser::DashMatch:
				case css3Parser::Hash:
				case css3Parser::Percentage:
				case css3Parser::Uri:
				case css3Parser::UnicodeRange:
				case css3Parser::MediaOnly:
				case css3Parser::Not:
				case css3Parser::And:
				case css3Parser::Dimension:
				case css3Parser::UnknownDimension:
				case css3Parser::Plus:
				case css3Parser::Minus:
				case css3Parser::Number:
				case css3Parser::String_:
				case css3Parser::Or:
				case css3Parser::From:
				case css3Parser::To:
				case css3Parser::Ident:
				case css3Parser::Function_:
				{
					setState(712);
					any_();
					break;
				}

				case css3Parser::T__0:
				case css3Parser::T__4:
				case css3Parser::T__14:
				case css3Parser::Cdo:
				case css3Parser::Cdc:
				{
					setState(713);
					unused();
					break;
				}

				default:
					throw NoViableAltException(this);
				}
				setState(718);
				_errHandler->sync(this);
				_la = _input->LA(1);
			}
			setState(719);
			match(css3Parser::T__3);
			setState(720);
			ws();
			break;
		}

		case 15:
		{
			enterOuterAlt(_localctx, 15);
			setState(722);
			match(css3Parser::T__9);
			setState(723);
			ws();
			setState(728);
			_errHandler->sync(this);
			_la = _input->LA(1);
			while ((((_la & ~0x3fULL) == 0) &&
				((1ULL << _la) &
					((1ULL << css3Parser::T__0) | (1ULL << css3Parser::T__1) |
						(1ULL << css3Parser::T__2) |
						(1ULL << css3Parser::T__4) |
						(1ULL << css3Parser::T__9) |
						(1ULL << css3Parser::T__14) |
						(1ULL << css3Parser::Cdo) | (1ULL << css3Parser::Cdc) |
						(1ULL << css3Parser::Includes) |
						(1ULL << css3Parser::DashMatch) |
						(1ULL << css3Parser::Hash) |
						(1ULL << css3Parser::Percentage) |
						(1ULL << css3Parser::Uri) |
						(1ULL << css3Parser::UnicodeRange) |
						(1ULL << css3Parser::MediaOnly) |
						(1ULL << css3Parser::Not) | (1ULL << css3Parser::And) |
						(1ULL << css3Parser::Dimension) |
						(1ULL << css3Parser::UnknownDimension) |
						(1ULL << css3Parser::Plus) |
						(1ULL << css3Parser::Minus) |
						(1ULL << css3Parser::Number) |
						(1ULL << css3Parser::String_) |
						(1ULL << css3Parser::Or) | (1ULL << css3Parser::From) |
						(1ULL << css3Parser::To) | (1ULL << css3Parser::Ident) |
						(1ULL << css3Parser::Function_))) != 0))
			{
				setState(726);
				_errHandler->sync(this);
				switch (_input->LA(1))
				{
				case css3Parser::T__1:
				case css3Parser::T__2:
				case css3Parser::T__9:
				case css3Parser::Includes:
				case css3Parser::DashMatch:
				case css3Parser::Hash:
				case css3Parser::Percentage:
				case css3Parser::Uri:
				case css3Parser::UnicodeRange:
				case css3Parser::MediaOnly:
				case css3Parser::Not:
				case css3Parser::And:
				case css3Parser::Dimension:
				case css3Parser::UnknownDimension:
				case css3Parser::Plus:
				case css3Parser::Minus:
				case css3Parser::Number:
				case css3Parser::String_:
				case css3Parser::Or:
				case css3Parser::From:
				case css3Parser::To:
				case css3Parser::Ident:
				case css3Parser::Function_:
				{
					setState(724);
					any_();
					break;
				}

				case css3Parser::T__0:
				case css3Parser::T__4:
				case css3Parser::T__14:
				case css3Parser::Cdo:
				case css3Parser::Cdc:
				{
					setState(725);
					unused();
					break;
				}

				default:
					throw NoViableAltException(this);
				}
				setState(730);
				_errHandler->sync(this);
				_la = _input->LA(1);
			}
			setState(731);
			match(css3Parser::T__11);
			setState(732);
			ws();
			break;
		}
		}
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- AtRuleContext
//------------------------------------------------------------------

css3Parser::AtRuleContext::AtRuleContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

size_t css3Parser::AtRuleContext::getRuleIndex() const
{
	return css3Parser::RuleAtRule;
}

void css3Parser::AtRuleContext::copyFrom(AtRuleContext* ctx)
{
	ParserRuleContext::copyFrom(ctx);
}

//----------------- UnknownAtRuleContext
//------------------------------------------------------------------

css3Parser::AtKeywordContext* css3Parser::UnknownAtRuleContext::atKeyword()
{
	return getRuleContext<css3Parser::AtKeywordContext>(0);
}

std::vector<css3Parser::WsContext*> css3Parser::UnknownAtRuleContext::ws()
{
	return getRuleContexts<css3Parser::WsContext>();
}

css3Parser::WsContext* css3Parser::UnknownAtRuleContext::ws(size_t i)
{
	return getRuleContext<css3Parser::WsContext>(i);
}

css3Parser::BlockContext* css3Parser::UnknownAtRuleContext::block()
{
	return getRuleContext<css3Parser::BlockContext>(0);
}

std::vector<css3Parser::Any_Context*> css3Parser::UnknownAtRuleContext::any_()
{
	return getRuleContexts<css3Parser::Any_Context>();
}

css3Parser::Any_Context* css3Parser::UnknownAtRuleContext::any_(size_t i)
{
	return getRuleContext<css3Parser::Any_Context>(i);
}

css3Parser::UnknownAtRuleContext::UnknownAtRuleContext(AtRuleContext* ctx)
{
	copyFrom(ctx);
}

void css3Parser::UnknownAtRuleContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterUnknownAtRule(this);
}
void css3Parser::UnknownAtRuleContext::exitRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitUnknownAtRule(this);
}
css3Parser::AtRuleContext* css3Parser::atRule()
{
	AtRuleContext* _localctx =
		_tracker.createInstance<AtRuleContext>(_ctx, getState());
	enterRule(_localctx, 90, css3Parser::RuleAtRule);
	size_t _la = 0;

	auto onExit = finally([=] { exitRule(); });
	try
	{
		_localctx = dynamic_cast<AtRuleContext*>(
			_tracker.createInstance<css3Parser::UnknownAtRuleContext>(
				_localctx));
		enterOuterAlt(_localctx, 1);
		setState(736);
		atKeyword();
		setState(737);
		ws();
		setState(741);
		_errHandler->sync(this);
		_la = _input->LA(1);
		while ((((_la & ~0x3fULL) == 0) &&
			((1ULL << _la) &
				((1ULL << css3Parser::T__1) | (1ULL << css3Parser::T__2) |
					(1ULL << css3Parser::T__9) |
					(1ULL << css3Parser::Includes) |
					(1ULL << css3Parser::DashMatch) |
					(1ULL << css3Parser::Hash) |
					(1ULL << css3Parser::Percentage) |
					(1ULL << css3Parser::Uri) |
					(1ULL << css3Parser::UnicodeRange) |
					(1ULL << css3Parser::MediaOnly) |
					(1ULL << css3Parser::Not) | (1ULL << css3Parser::And) |
					(1ULL << css3Parser::Dimension) |
					(1ULL << css3Parser::UnknownDimension) |
					(1ULL << css3Parser::Plus) | (1ULL << css3Parser::Minus) |
					(1ULL << css3Parser::Number) |
					(1ULL << css3Parser::String_) | (1ULL << css3Parser::Or) |
					(1ULL << css3Parser::From) | (1ULL << css3Parser::To) |
					(1ULL << css3Parser::Ident) |
					(1ULL << css3Parser::Function_))) != 0))
		{
			setState(738);
			any_();
			setState(743);
			_errHandler->sync(this);
			_la = _input->LA(1);
		}
		setState(747);
		_errHandler->sync(this);
		switch (_input->LA(1))
		{
		case css3Parser::T__4:
		{
			setState(744);
			block();
			break;
		}

		case css3Parser::T__0:
		{
			setState(745);
			match(css3Parser::T__0);
			setState(746);
			ws();
			break;
		}

		default:
			throw NoViableAltException(this);
		}
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- AtKeywordContext
//------------------------------------------------------------------

css3Parser::AtKeywordContext::AtKeywordContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

css3Parser::IdentContext* css3Parser::AtKeywordContext::ident()
{
	return getRuleContext<css3Parser::IdentContext>(0);
}

size_t css3Parser::AtKeywordContext::getRuleIndex() const
{
	return css3Parser::RuleAtKeyword;
}

void css3Parser::AtKeywordContext::enterRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterAtKeyword(this);
}

void css3Parser::AtKeywordContext::exitRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitAtKeyword(this);
}

css3Parser::AtKeywordContext* css3Parser::atKeyword()
{
	AtKeywordContext* _localctx =
		_tracker.createInstance<AtKeywordContext>(_ctx, getState());
	enterRule(_localctx, 92, css3Parser::RuleAtKeyword);

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(749);
		match(css3Parser::T__14);
		setState(750);
		ident();
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- UnusedContext
//------------------------------------------------------------------

css3Parser::UnusedContext::UnusedContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

css3Parser::BlockContext* css3Parser::UnusedContext::block()
{
	return getRuleContext<css3Parser::BlockContext>(0);
}

css3Parser::AtKeywordContext* css3Parser::UnusedContext::atKeyword()
{
	return getRuleContext<css3Parser::AtKeywordContext>(0);
}

css3Parser::WsContext* css3Parser::UnusedContext::ws()
{
	return getRuleContext<css3Parser::WsContext>(0);
}

tree::TerminalNode* css3Parser::UnusedContext::Cdo()
{
	return getToken(css3Parser::Cdo, 0);
}

tree::TerminalNode* css3Parser::UnusedContext::Cdc()
{
	return getToken(css3Parser::Cdc, 0);
}

size_t css3Parser::UnusedContext::getRuleIndex() const
{
	return css3Parser::RuleUnused;
}

void css3Parser::UnusedContext::enterRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterUnused(this);
}

void css3Parser::UnusedContext::exitRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitUnused(this);
}

css3Parser::UnusedContext* css3Parser::unused()
{
	UnusedContext* _localctx =
		_tracker.createInstance<UnusedContext>(_ctx, getState());
	enterRule(_localctx, 94, css3Parser::RuleUnused);

	auto onExit = finally([=] { exitRule(); });
	try
	{
		setState(762);
		_errHandler->sync(this);
		switch (_input->LA(1))
		{
		case css3Parser::T__4:
		{
			enterOuterAlt(_localctx, 1);
			setState(752);
			block();
			break;
		}

		case css3Parser::T__14:
		{
			enterOuterAlt(_localctx, 2);
			setState(753);
			atKeyword();
			setState(754);
			ws();
			break;
		}

		case css3Parser::T__0:
		{
			enterOuterAlt(_localctx, 3);
			setState(756);
			match(css3Parser::T__0);
			setState(757);
			ws();
			break;
		}

		case css3Parser::Cdo:
		{
			enterOuterAlt(_localctx, 4);
			setState(758);
			match(css3Parser::Cdo);
			setState(759);
			ws();
			break;
		}

		case css3Parser::Cdc:
		{
			enterOuterAlt(_localctx, 5);
			setState(760);
			match(css3Parser::Cdc);
			setState(761);
			ws();
			break;
		}

		default:
			throw NoViableAltException(this);
		}
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- BlockContext
//------------------------------------------------------------------

css3Parser::BlockContext::BlockContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

std::vector<css3Parser::WsContext*> css3Parser::BlockContext::ws()
{
	return getRuleContexts<css3Parser::WsContext>();
}

css3Parser::WsContext* css3Parser::BlockContext::ws(size_t i)
{
	return getRuleContext<css3Parser::WsContext>(i);
}

std::vector<css3Parser::DeclarationListContext*>
css3Parser::BlockContext::declarationList()
{
	return getRuleContexts<css3Parser::DeclarationListContext>();
}

css3Parser::DeclarationListContext* css3Parser::BlockContext::declarationList(
	size_t i)
{
	return getRuleContext<css3Parser::DeclarationListContext>(i);
}

std::vector<css3Parser::NestedStatementContext*>
css3Parser::BlockContext::nestedStatement()
{
	return getRuleContexts<css3Parser::NestedStatementContext>();
}

css3Parser::NestedStatementContext* css3Parser::BlockContext::nestedStatement(
	size_t i)
{
	return getRuleContext<css3Parser::NestedStatementContext>(i);
}

std::vector<css3Parser::Any_Context*> css3Parser::BlockContext::any_()
{
	return getRuleContexts<css3Parser::Any_Context>();
}

css3Parser::Any_Context* css3Parser::BlockContext::any_(size_t i)
{
	return getRuleContext<css3Parser::Any_Context>(i);
}

std::vector<css3Parser::BlockContext*> css3Parser::BlockContext::block()
{
	return getRuleContexts<css3Parser::BlockContext>();
}

css3Parser::BlockContext* css3Parser::BlockContext::block(size_t i)
{
	return getRuleContext<css3Parser::BlockContext>(i);
}

std::vector<css3Parser::AtKeywordContext*> css3Parser::BlockContext::atKeyword()
{
	return getRuleContexts<css3Parser::AtKeywordContext>();
}

css3Parser::AtKeywordContext* css3Parser::BlockContext::atKeyword(size_t i)
{
	return getRuleContext<css3Parser::AtKeywordContext>(i);
}

size_t css3Parser::BlockContext::getRuleIndex() const
{
	return css3Parser::RuleBlock;
}

void css3Parser::BlockContext::enterRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterBlock(this);
}

void css3Parser::BlockContext::exitRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitBlock(this);
}

css3Parser::BlockContext* css3Parser::block()
{
	BlockContext* _localctx =
		_tracker.createInstance<BlockContext>(_ctx, getState());
	enterRule(_localctx, 96, css3Parser::RuleBlock);
	size_t _la = 0;

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(764);
		match(css3Parser::T__4);
		setState(765);
		ws();
		setState(777);
		_errHandler->sync(this);
		_la = _input->LA(1);
		while ((((_la & ~0x3fULL) == 0) &&
			((1ULL << _la) &
				((1ULL << css3Parser::T__0) | (1ULL << css3Parser::T__1) |
					(1ULL << css3Parser::T__2) | (1ULL << css3Parser::T__4) |
					(1ULL << css3Parser::T__6) | (1ULL << css3Parser::T__7) |
					(1ULL << css3Parser::T__8) | (1ULL << css3Parser::T__9) |
					(1ULL << css3Parser::T__13) | (1ULL << css3Parser::T__14) |
					(1ULL << css3Parser::Includes) |
					(1ULL << css3Parser::DashMatch) |
					(1ULL << css3Parser::Hash) | (1ULL << css3Parser::Page) |
					(1ULL << css3Parser::Media) |
					(1ULL << css3Parser::Percentage) |
					(1ULL << css3Parser::Uri) |
					(1ULL << css3Parser::UnicodeRange) |
					(1ULL << css3Parser::MediaOnly) |
					(1ULL << css3Parser::Not) | (1ULL << css3Parser::And) |
					(1ULL << css3Parser::Dimension) |
					(1ULL << css3Parser::UnknownDimension) |
					(1ULL << css3Parser::Plus) | (1ULL << css3Parser::Minus) |
					(1ULL << css3Parser::PseudoNot) |
					(1ULL << css3Parser::Number) |
					(1ULL << css3Parser::String_) |
					(1ULL << css3Parser::FontFace) |
					(1ULL << css3Parser::Supports) | (1ULL << css3Parser::Or) |
					(1ULL << css3Parser::Keyframes) |
					(1ULL << css3Parser::From) | (1ULL << css3Parser::To) |
					(1ULL << css3Parser::Viewport) |
					(1ULL << css3Parser::CounterStyle) |
					(1ULL << css3Parser::FontFeatureValues) |
					(1ULL << css3Parser::Variable) |
					(1ULL << css3Parser::Ident) |
					(1ULL << css3Parser::Function_))) != 0))
		{
			setState(775);
			_errHandler->sync(this);
			switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
				_input, 74, _ctx))
			{
			case 1:
			{
				setState(766);
				declarationList();
				break;
			}

			case 2:
			{
				setState(767);
				nestedStatement();
				break;
			}

			case 3:
			{
				setState(768);
				any_();
				break;
			}

			case 4:
			{
				setState(769);
				block();
				break;
			}

			case 5:
			{
				setState(770);
				atKeyword();
				setState(771);
				ws();
				break;
			}

			case 6:
			{
				setState(773);
				match(css3Parser::T__0);
				setState(774);
				ws();
				break;
			}
			}
			setState(779);
			_errHandler->sync(this);
			_la = _input->LA(1);
		}
		setState(780);
		match(css3Parser::T__5);
		setState(781);
		ws();
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- NestedStatementContext
//------------------------------------------------------------------

css3Parser::NestedStatementContext::NestedStatementContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

css3Parser::RulesetContext* css3Parser::NestedStatementContext::ruleset()
{
	return getRuleContext<css3Parser::RulesetContext>(0);
}

css3Parser::MediaContext* css3Parser::NestedStatementContext::media()
{
	return getRuleContext<css3Parser::MediaContext>(0);
}

css3Parser::PageContext* css3Parser::NestedStatementContext::page()
{
	return getRuleContext<css3Parser::PageContext>(0);
}

css3Parser::FontFaceRuleContext*
css3Parser::NestedStatementContext::fontFaceRule()
{
	return getRuleContext<css3Parser::FontFaceRuleContext>(0);
}

css3Parser::KeyframesRuleContext*
css3Parser::NestedStatementContext::keyframesRule()
{
	return getRuleContext<css3Parser::KeyframesRuleContext>(0);
}

css3Parser::SupportsRuleContext*
css3Parser::NestedStatementContext::supportsRule()
{
	return getRuleContext<css3Parser::SupportsRuleContext>(0);
}

css3Parser::ViewportContext* css3Parser::NestedStatementContext::viewport()
{
	return getRuleContext<css3Parser::ViewportContext>(0);
}

css3Parser::CounterStyleContext*
css3Parser::NestedStatementContext::counterStyle()
{
	return getRuleContext<css3Parser::CounterStyleContext>(0);
}

css3Parser::FontFeatureValuesRuleContext*
css3Parser::NestedStatementContext::fontFeatureValuesRule()
{
	return getRuleContext<css3Parser::FontFeatureValuesRuleContext>(0);
}

css3Parser::AtRuleContext* css3Parser::NestedStatementContext::atRule()
{
	return getRuleContext<css3Parser::AtRuleContext>(0);
}

size_t css3Parser::NestedStatementContext::getRuleIndex() const
{
	return css3Parser::RuleNestedStatement;
}

void css3Parser::NestedStatementContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterNestedStatement(this);
}

void css3Parser::NestedStatementContext::exitRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitNestedStatement(this);
}

css3Parser::NestedStatementContext* css3Parser::nestedStatement()
{
	NestedStatementContext* _localctx =
		_tracker.createInstance<NestedStatementContext>(_ctx, getState());
	enterRule(_localctx, 98, css3Parser::RuleNestedStatement);

	auto onExit = finally([=] { exitRule(); });
	try
	{
		setState(793);
		_errHandler->sync(this);
		switch (_input->LA(1))
		{
		case css3Parser::T__1:
		case css3Parser::T__2:
		case css3Parser::T__4:
		case css3Parser::T__6:
		case css3Parser::T__7:
		case css3Parser::T__8:
		case css3Parser::T__9:
		case css3Parser::Includes:
		case css3Parser::DashMatch:
		case css3Parser::Hash:
		case css3Parser::Percentage:
		case css3Parser::Uri:
		case css3Parser::UnicodeRange:
		case css3Parser::MediaOnly:
		case css3Parser::Not:
		case css3Parser::And:
		case css3Parser::Dimension:
		case css3Parser::UnknownDimension:
		case css3Parser::Plus:
		case css3Parser::Minus:
		case css3Parser::PseudoNot:
		case css3Parser::Number:
		case css3Parser::String_:
		case css3Parser::Or:
		case css3Parser::From:
		case css3Parser::To:
		case css3Parser::Ident:
		case css3Parser::Function_:
		{
			enterOuterAlt(_localctx, 1);
			setState(783);
			ruleset();
			break;
		}

		case css3Parser::Media:
		{
			enterOuterAlt(_localctx, 2);
			setState(784);
			media();
			break;
		}

		case css3Parser::Page:
		{
			enterOuterAlt(_localctx, 3);
			setState(785);
			page();
			break;
		}

		case css3Parser::FontFace:
		{
			enterOuterAlt(_localctx, 4);
			setState(786);
			fontFaceRule();
			break;
		}

		case css3Parser::Keyframes:
		{
			enterOuterAlt(_localctx, 5);
			setState(787);
			keyframesRule();
			break;
		}

		case css3Parser::Supports:
		{
			enterOuterAlt(_localctx, 6);
			setState(788);
			supportsRule();
			break;
		}

		case css3Parser::Viewport:
		{
			enterOuterAlt(_localctx, 7);
			setState(789);
			viewport();
			break;
		}

		case css3Parser::CounterStyle:
		{
			enterOuterAlt(_localctx, 8);
			setState(790);
			counterStyle();
			break;
		}

		case css3Parser::FontFeatureValues:
		{
			enterOuterAlt(_localctx, 9);
			setState(791);
			fontFeatureValuesRule();
			break;
		}

		case css3Parser::T__14:
		{
			enterOuterAlt(_localctx, 10);
			setState(792);
			atRule();
			break;
		}

		default:
			throw NoViableAltException(this);
		}
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- GroupRuleBodyContext
//------------------------------------------------------------------

css3Parser::GroupRuleBodyContext::GroupRuleBodyContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

std::vector<css3Parser::WsContext*> css3Parser::GroupRuleBodyContext::ws()
{
	return getRuleContexts<css3Parser::WsContext>();
}

css3Parser::WsContext* css3Parser::GroupRuleBodyContext::ws(size_t i)
{
	return getRuleContext<css3Parser::WsContext>(i);
}

std::vector<css3Parser::NestedStatementContext*>
css3Parser::GroupRuleBodyContext::nestedStatement()
{
	return getRuleContexts<css3Parser::NestedStatementContext>();
}

css3Parser::NestedStatementContext*
css3Parser::GroupRuleBodyContext::nestedStatement(size_t i)
{
	return getRuleContext<css3Parser::NestedStatementContext>(i);
}

size_t css3Parser::GroupRuleBodyContext::getRuleIndex() const
{
	return css3Parser::RuleGroupRuleBody;
}

void css3Parser::GroupRuleBodyContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterGroupRuleBody(this);
}

void css3Parser::GroupRuleBodyContext::exitRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitGroupRuleBody(this);
}

css3Parser::GroupRuleBodyContext* css3Parser::groupRuleBody()
{
	GroupRuleBodyContext* _localctx =
		_tracker.createInstance<GroupRuleBodyContext>(_ctx, getState());
	enterRule(_localctx, 100, css3Parser::RuleGroupRuleBody);
	size_t _la = 0;

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(795);
		match(css3Parser::T__4);
		setState(796);
		ws();
		setState(800);
		_errHandler->sync(this);
		_la = _input->LA(1);
		while ((((_la & ~0x3fULL) == 0) &&
			((1ULL << _la) &
				((1ULL << css3Parser::T__1) | (1ULL << css3Parser::T__2) |
					(1ULL << css3Parser::T__4) | (1ULL << css3Parser::T__6) |
					(1ULL << css3Parser::T__7) | (1ULL << css3Parser::T__8) |
					(1ULL << css3Parser::T__9) | (1ULL << css3Parser::T__14) |
					(1ULL << css3Parser::Includes) |
					(1ULL << css3Parser::DashMatch) |
					(1ULL << css3Parser::Hash) | (1ULL << css3Parser::Page) |
					(1ULL << css3Parser::Media) |
					(1ULL << css3Parser::Percentage) |
					(1ULL << css3Parser::Uri) |
					(1ULL << css3Parser::UnicodeRange) |
					(1ULL << css3Parser::MediaOnly) |
					(1ULL << css3Parser::Not) | (1ULL << css3Parser::And) |
					(1ULL << css3Parser::Dimension) |
					(1ULL << css3Parser::UnknownDimension) |
					(1ULL << css3Parser::Plus) | (1ULL << css3Parser::Minus) |
					(1ULL << css3Parser::PseudoNot) |
					(1ULL << css3Parser::Number) |
					(1ULL << css3Parser::String_) |
					(1ULL << css3Parser::FontFace) |
					(1ULL << css3Parser::Supports) | (1ULL << css3Parser::Or) |
					(1ULL << css3Parser::Keyframes) |
					(1ULL << css3Parser::From) | (1ULL << css3Parser::To) |
					(1ULL << css3Parser::Viewport) |
					(1ULL << css3Parser::CounterStyle) |
					(1ULL << css3Parser::FontFeatureValues) |
					(1ULL << css3Parser::Ident) |
					(1ULL << css3Parser::Function_))) != 0))
		{
			setState(797);
			nestedStatement();
			setState(802);
			_errHandler->sync(this);
			_la = _input->LA(1);
		}
		setState(803);
		match(css3Parser::T__5);
		setState(804);
		ws();
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- SupportsRuleContext
//------------------------------------------------------------------

css3Parser::SupportsRuleContext::SupportsRuleContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

tree::TerminalNode* css3Parser::SupportsRuleContext::Supports()
{
	return getToken(css3Parser::Supports, 0);
}

std::vector<css3Parser::WsContext*> css3Parser::SupportsRuleContext::ws()
{
	return getRuleContexts<css3Parser::WsContext>();
}

css3Parser::WsContext* css3Parser::SupportsRuleContext::ws(size_t i)
{
	return getRuleContext<css3Parser::WsContext>(i);
}

css3Parser::SupportsConditionContext*
css3Parser::SupportsRuleContext::supportsCondition()
{
	return getRuleContext<css3Parser::SupportsConditionContext>(0);
}

css3Parser::GroupRuleBodyContext*
css3Parser::SupportsRuleContext::groupRuleBody()
{
	return getRuleContext<css3Parser::GroupRuleBodyContext>(0);
}

size_t css3Parser::SupportsRuleContext::getRuleIndex() const
{
	return css3Parser::RuleSupportsRule;
}

void css3Parser::SupportsRuleContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterSupportsRule(this);
}

void css3Parser::SupportsRuleContext::exitRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitSupportsRule(this);
}

css3Parser::SupportsRuleContext* css3Parser::supportsRule()
{
	SupportsRuleContext* _localctx =
		_tracker.createInstance<SupportsRuleContext>(_ctx, getState());
	enterRule(_localctx, 102, css3Parser::RuleSupportsRule);

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(806);
		match(css3Parser::Supports);
		setState(807);
		ws();
		setState(808);
		supportsCondition();
		setState(809);
		ws();
		setState(810);
		groupRuleBody();
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- SupportsConditionContext
//------------------------------------------------------------------

css3Parser::SupportsConditionContext::SupportsConditionContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

css3Parser::SupportsNegationContext*
css3Parser::SupportsConditionContext::supportsNegation()
{
	return getRuleContext<css3Parser::SupportsNegationContext>(0);
}

css3Parser::SupportsConjunctionContext*
css3Parser::SupportsConditionContext::supportsConjunction()
{
	return getRuleContext<css3Parser::SupportsConjunctionContext>(0);
}

css3Parser::SupportsDisjunctionContext*
css3Parser::SupportsConditionContext::supportsDisjunction()
{
	return getRuleContext<css3Parser::SupportsDisjunctionContext>(0);
}

css3Parser::SupportsConditionInParensContext*
css3Parser::SupportsConditionContext::supportsConditionInParens()
{
	return getRuleContext<css3Parser::SupportsConditionInParensContext>(0);
}

size_t css3Parser::SupportsConditionContext::getRuleIndex() const
{
	return css3Parser::RuleSupportsCondition;
}

void css3Parser::SupportsConditionContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterSupportsCondition(this);
}

void css3Parser::SupportsConditionContext::exitRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitSupportsCondition(this);
}

css3Parser::SupportsConditionContext* css3Parser::supportsCondition()
{
	SupportsConditionContext* _localctx =
		_tracker.createInstance<SupportsConditionContext>(_ctx, getState());
	enterRule(_localctx, 104, css3Parser::RuleSupportsCondition);

	auto onExit = finally([=] { exitRule(); });
	try
	{
		setState(816);
		_errHandler->sync(this);
		switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
			_input, 78, _ctx))
		{
		case 1:
		{
			enterOuterAlt(_localctx, 1);
			setState(812);
			supportsNegation();
			break;
		}

		case 2:
		{
			enterOuterAlt(_localctx, 2);
			setState(813);
			supportsConjunction();
			break;
		}

		case 3:
		{
			enterOuterAlt(_localctx, 3);
			setState(814);
			supportsDisjunction();
			break;
		}

		case 4:
		{
			enterOuterAlt(_localctx, 4);
			setState(815);
			supportsConditionInParens();
			break;
		}
		}
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- SupportsConditionInParensContext
//------------------------------------------------------------------

css3Parser::SupportsConditionInParensContext::SupportsConditionInParensContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

std::vector<css3Parser::WsContext*>
css3Parser::SupportsConditionInParensContext::ws()
{
	return getRuleContexts<css3Parser::WsContext>();
}

css3Parser::WsContext* css3Parser::SupportsConditionInParensContext::ws(
	size_t i)
{
	return getRuleContext<css3Parser::WsContext>(i);
}

css3Parser::SupportsConditionContext*
css3Parser::SupportsConditionInParensContext::supportsCondition()
{
	return getRuleContext<css3Parser::SupportsConditionContext>(0);
}

css3Parser::SupportsDeclarationConditionContext*
css3Parser::SupportsConditionInParensContext::supportsDeclarationCondition()
{
	return getRuleContext<css3Parser::SupportsDeclarationConditionContext>(0);
}

css3Parser::GeneralEnclosedContext*
css3Parser::SupportsConditionInParensContext::generalEnclosed()
{
	return getRuleContext<css3Parser::GeneralEnclosedContext>(0);
}

size_t css3Parser::SupportsConditionInParensContext::getRuleIndex() const
{
	return css3Parser::RuleSupportsConditionInParens;
}

void css3Parser::SupportsConditionInParensContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterSupportsConditionInParens(this);
}

void css3Parser::SupportsConditionInParensContext::exitRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitSupportsConditionInParens(this);
}

css3Parser::SupportsConditionInParensContext*
css3Parser::supportsConditionInParens()
{
	SupportsConditionInParensContext* _localctx =
		_tracker.createInstance<SupportsConditionInParensContext>(
			_ctx, getState());
	enterRule(_localctx, 106, css3Parser::RuleSupportsConditionInParens);

	auto onExit = finally([=] { exitRule(); });
	try
	{
		setState(826);
		_errHandler->sync(this);
		switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
			_input, 79, _ctx))
		{
		case 1:
		{
			enterOuterAlt(_localctx, 1);
			setState(818);
			match(css3Parser::T__1);
			setState(819);
			ws();
			setState(820);
			supportsCondition();
			setState(821);
			ws();
			setState(822);
			match(css3Parser::T__3);
			break;
		}

		case 2:
		{
			enterOuterAlt(_localctx, 2);
			setState(824);
			supportsDeclarationCondition();
			break;
		}

		case 3:
		{
			enterOuterAlt(_localctx, 3);
			setState(825);
			generalEnclosed();
			break;
		}
		}
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- SupportsNegationContext
//------------------------------------------------------------------

css3Parser::SupportsNegationContext::SupportsNegationContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

tree::TerminalNode* css3Parser::SupportsNegationContext::Not()
{
	return getToken(css3Parser::Not, 0);
}

std::vector<css3Parser::WsContext*> css3Parser::SupportsNegationContext::ws()
{
	return getRuleContexts<css3Parser::WsContext>();
}

css3Parser::WsContext* css3Parser::SupportsNegationContext::ws(size_t i)
{
	return getRuleContext<css3Parser::WsContext>(i);
}

tree::TerminalNode* css3Parser::SupportsNegationContext::Space()
{
	return getToken(css3Parser::Space, 0);
}

css3Parser::SupportsConditionInParensContext*
css3Parser::SupportsNegationContext::supportsConditionInParens()
{
	return getRuleContext<css3Parser::SupportsConditionInParensContext>(0);
}

size_t css3Parser::SupportsNegationContext::getRuleIndex() const
{
	return css3Parser::RuleSupportsNegation;
}

void css3Parser::SupportsNegationContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterSupportsNegation(this);
}

void css3Parser::SupportsNegationContext::exitRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitSupportsNegation(this);
}

css3Parser::SupportsNegationContext* css3Parser::supportsNegation()
{
	SupportsNegationContext* _localctx =
		_tracker.createInstance<SupportsNegationContext>(_ctx, getState());
	enterRule(_localctx, 108, css3Parser::RuleSupportsNegation);

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(828);
		match(css3Parser::Not);
		setState(829);
		ws();
		setState(830);
		match(css3Parser::Space);
		setState(831);
		ws();
		setState(832);
		supportsConditionInParens();
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- SupportsConjunctionContext
//------------------------------------------------------------------

css3Parser::SupportsConjunctionContext::SupportsConjunctionContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

std::vector<css3Parser::SupportsConditionInParensContext*>
css3Parser::SupportsConjunctionContext::supportsConditionInParens()
{
	return getRuleContexts<css3Parser::SupportsConditionInParensContext>();
}

css3Parser::SupportsConditionInParensContext*
css3Parser::SupportsConjunctionContext::supportsConditionInParens(size_t i)
{
	return getRuleContext<css3Parser::SupportsConditionInParensContext>(i);
}

std::vector<css3Parser::WsContext*> css3Parser::SupportsConjunctionContext::ws()
{
	return getRuleContexts<css3Parser::WsContext>();
}

css3Parser::WsContext* css3Parser::SupportsConjunctionContext::ws(size_t i)
{
	return getRuleContext<css3Parser::WsContext>(i);
}

std::vector<tree::TerminalNode*> css3Parser::SupportsConjunctionContext::Space()
{
	return getTokens(css3Parser::Space);
}

tree::TerminalNode* css3Parser::SupportsConjunctionContext::Space(size_t i)
{
	return getToken(css3Parser::Space, i);
}

std::vector<tree::TerminalNode*> css3Parser::SupportsConjunctionContext::And()
{
	return getTokens(css3Parser::And);
}

tree::TerminalNode* css3Parser::SupportsConjunctionContext::And(size_t i)
{
	return getToken(css3Parser::And, i);
}

size_t css3Parser::SupportsConjunctionContext::getRuleIndex() const
{
	return css3Parser::RuleSupportsConjunction;
}

void css3Parser::SupportsConjunctionContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterSupportsConjunction(this);
}

void css3Parser::SupportsConjunctionContext::exitRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitSupportsConjunction(this);
}

css3Parser::SupportsConjunctionContext* css3Parser::supportsConjunction()
{
	SupportsConjunctionContext* _localctx =
		_tracker.createInstance<SupportsConjunctionContext>(_ctx, getState());
	enterRule(_localctx, 110, css3Parser::RuleSupportsConjunction);

	auto onExit = finally([=] { exitRule(); });
	try
	{
		size_t alt;
		enterOuterAlt(_localctx, 1);
		setState(834);
		supportsConditionInParens();
		setState(844);
		_errHandler->sync(this);
		alt = 1;
		do
		{
			switch (alt)
			{
			case 1:
			{
				setState(835);
				ws();
				setState(836);
				match(css3Parser::Space);
				setState(837);
				ws();
				setState(838);
				match(css3Parser::And);
				setState(839);
				ws();
				setState(840);
				match(css3Parser::Space);
				setState(841);
				ws();
				setState(842);
				supportsConditionInParens();
				break;
			}

			default:
				throw NoViableAltException(this);
			}
			setState(846);
			_errHandler->sync(this);
			alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
				_input, 80, _ctx);
		} while (alt != 2 && alt != atn::ATN::INVALID_ALT_NUMBER);
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- SupportsDisjunctionContext
//------------------------------------------------------------------

css3Parser::SupportsDisjunctionContext::SupportsDisjunctionContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

std::vector<css3Parser::SupportsConditionInParensContext*>
css3Parser::SupportsDisjunctionContext::supportsConditionInParens()
{
	return getRuleContexts<css3Parser::SupportsConditionInParensContext>();
}

css3Parser::SupportsConditionInParensContext*
css3Parser::SupportsDisjunctionContext::supportsConditionInParens(size_t i)
{
	return getRuleContext<css3Parser::SupportsConditionInParensContext>(i);
}

std::vector<css3Parser::WsContext*> css3Parser::SupportsDisjunctionContext::ws()
{
	return getRuleContexts<css3Parser::WsContext>();
}

css3Parser::WsContext* css3Parser::SupportsDisjunctionContext::ws(size_t i)
{
	return getRuleContext<css3Parser::WsContext>(i);
}

std::vector<tree::TerminalNode*> css3Parser::SupportsDisjunctionContext::Space()
{
	return getTokens(css3Parser::Space);
}

tree::TerminalNode* css3Parser::SupportsDisjunctionContext::Space(size_t i)
{
	return getToken(css3Parser::Space, i);
}

std::vector<tree::TerminalNode*> css3Parser::SupportsDisjunctionContext::Or()
{
	return getTokens(css3Parser::Or);
}

tree::TerminalNode* css3Parser::SupportsDisjunctionContext::Or(size_t i)
{
	return getToken(css3Parser::Or, i);
}

size_t css3Parser::SupportsDisjunctionContext::getRuleIndex() const
{
	return css3Parser::RuleSupportsDisjunction;
}

void css3Parser::SupportsDisjunctionContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterSupportsDisjunction(this);
}

void css3Parser::SupportsDisjunctionContext::exitRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitSupportsDisjunction(this);
}

css3Parser::SupportsDisjunctionContext* css3Parser::supportsDisjunction()
{
	SupportsDisjunctionContext* _localctx =
		_tracker.createInstance<SupportsDisjunctionContext>(_ctx, getState());
	enterRule(_localctx, 112, css3Parser::RuleSupportsDisjunction);

	auto onExit = finally([=] { exitRule(); });
	try
	{
		size_t alt;
		enterOuterAlt(_localctx, 1);
		setState(848);
		supportsConditionInParens();
		setState(858);
		_errHandler->sync(this);
		alt = 1;
		do
		{
			switch (alt)
			{
			case 1:
			{
				setState(849);
				ws();
				setState(850);
				match(css3Parser::Space);
				setState(851);
				ws();
				setState(852);
				match(css3Parser::Or);
				setState(853);
				ws();
				setState(854);
				match(css3Parser::Space);
				setState(855);
				ws();
				setState(856);
				supportsConditionInParens();
				break;
			}

			default:
				throw NoViableAltException(this);
			}
			setState(860);
			_errHandler->sync(this);
			alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
				_input, 81, _ctx);
		} while (alt != 2 && alt != atn::ATN::INVALID_ALT_NUMBER);
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- SupportsDeclarationConditionContext
//------------------------------------------------------------------

css3Parser::SupportsDeclarationConditionContext::
	SupportsDeclarationConditionContext(
		ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

css3Parser::WsContext* css3Parser::SupportsDeclarationConditionContext::ws()
{
	return getRuleContext<css3Parser::WsContext>(0);
}

css3Parser::DeclarationContext*
css3Parser::SupportsDeclarationConditionContext::declaration()
{
	return getRuleContext<css3Parser::DeclarationContext>(0);
}

size_t css3Parser::SupportsDeclarationConditionContext::getRuleIndex() const
{
	return css3Parser::RuleSupportsDeclarationCondition;
}

void css3Parser::SupportsDeclarationConditionContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterSupportsDeclarationCondition(this);
}

void css3Parser::SupportsDeclarationConditionContext::exitRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitSupportsDeclarationCondition(this);
}

css3Parser::SupportsDeclarationConditionContext*
css3Parser::supportsDeclarationCondition()
{
	SupportsDeclarationConditionContext* _localctx =
		_tracker.createInstance<SupportsDeclarationConditionContext>(
			_ctx, getState());
	enterRule(_localctx, 114, css3Parser::RuleSupportsDeclarationCondition);

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(862);
		match(css3Parser::T__1);
		setState(863);
		ws();
		setState(864);
		declaration();
		setState(865);
		match(css3Parser::T__3);
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- GeneralEnclosedContext
//------------------------------------------------------------------

css3Parser::GeneralEnclosedContext::GeneralEnclosedContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

tree::TerminalNode* css3Parser::GeneralEnclosedContext::Function_()
{
	return getToken(css3Parser::Function_, 0);
}

std::vector<css3Parser::Any_Context*> css3Parser::GeneralEnclosedContext::any_()
{
	return getRuleContexts<css3Parser::Any_Context>();
}

css3Parser::Any_Context* css3Parser::GeneralEnclosedContext::any_(size_t i)
{
	return getRuleContext<css3Parser::Any_Context>(i);
}

std::vector<css3Parser::UnusedContext*>
css3Parser::GeneralEnclosedContext::unused()
{
	return getRuleContexts<css3Parser::UnusedContext>();
}

css3Parser::UnusedContext* css3Parser::GeneralEnclosedContext::unused(size_t i)
{
	return getRuleContext<css3Parser::UnusedContext>(i);
}

size_t css3Parser::GeneralEnclosedContext::getRuleIndex() const
{
	return css3Parser::RuleGeneralEnclosed;
}

void css3Parser::GeneralEnclosedContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterGeneralEnclosed(this);
}

void css3Parser::GeneralEnclosedContext::exitRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitGeneralEnclosed(this);
}

css3Parser::GeneralEnclosedContext* css3Parser::generalEnclosed()
{
	GeneralEnclosedContext* _localctx =
		_tracker.createInstance<GeneralEnclosedContext>(_ctx, getState());
	enterRule(_localctx, 116, css3Parser::RuleGeneralEnclosed);
	size_t _la = 0;

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(867);
		_la = _input->LA(1);
		if (!(_la == css3Parser::T__1

				|| _la == css3Parser::Function_))
		{
			_errHandler->recoverInline(this);
		}
		else
		{
			_errHandler->reportMatch(this);
			consume();
		}
		setState(872);
		_errHandler->sync(this);
		_la = _input->LA(1);
		while ((((_la & ~0x3fULL) == 0) &&
			((1ULL << _la) &
				((1ULL << css3Parser::T__0) | (1ULL << css3Parser::T__1) |
					(1ULL << css3Parser::T__2) | (1ULL << css3Parser::T__4) |
					(1ULL << css3Parser::T__9) | (1ULL << css3Parser::T__14) |
					(1ULL << css3Parser::Cdo) | (1ULL << css3Parser::Cdc) |
					(1ULL << css3Parser::Includes) |
					(1ULL << css3Parser::DashMatch) |
					(1ULL << css3Parser::Hash) |
					(1ULL << css3Parser::Percentage) |
					(1ULL << css3Parser::Uri) |
					(1ULL << css3Parser::UnicodeRange) |
					(1ULL << css3Parser::MediaOnly) |
					(1ULL << css3Parser::Not) | (1ULL << css3Parser::And) |
					(1ULL << css3Parser::Dimension) |
					(1ULL << css3Parser::UnknownDimension) |
					(1ULL << css3Parser::Plus) | (1ULL << css3Parser::Minus) |
					(1ULL << css3Parser::Number) |
					(1ULL << css3Parser::String_) | (1ULL << css3Parser::Or) |
					(1ULL << css3Parser::From) | (1ULL << css3Parser::To) |
					(1ULL << css3Parser::Ident) |
					(1ULL << css3Parser::Function_))) != 0))
		{
			setState(870);
			_errHandler->sync(this);
			switch (_input->LA(1))
			{
			case css3Parser::T__1:
			case css3Parser::T__2:
			case css3Parser::T__9:
			case css3Parser::Includes:
			case css3Parser::DashMatch:
			case css3Parser::Hash:
			case css3Parser::Percentage:
			case css3Parser::Uri:
			case css3Parser::UnicodeRange:
			case css3Parser::MediaOnly:
			case css3Parser::Not:
			case css3Parser::And:
			case css3Parser::Dimension:
			case css3Parser::UnknownDimension:
			case css3Parser::Plus:
			case css3Parser::Minus:
			case css3Parser::Number:
			case css3Parser::String_:
			case css3Parser::Or:
			case css3Parser::From:
			case css3Parser::To:
			case css3Parser::Ident:
			case css3Parser::Function_:
			{
				setState(868);
				any_();
				break;
			}

			case css3Parser::T__0:
			case css3Parser::T__4:
			case css3Parser::T__14:
			case css3Parser::Cdo:
			case css3Parser::Cdc:
			{
				setState(869);
				unused();
				break;
			}

			default:
				throw NoViableAltException(this);
			}
			setState(874);
			_errHandler->sync(this);
			_la = _input->LA(1);
		}
		setState(875);
		match(css3Parser::T__3);
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- Var_Context
//------------------------------------------------------------------

css3Parser::Var_Context::Var_Context(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

tree::TerminalNode* css3Parser::Var_Context::Var()
{
	return getToken(css3Parser::Var, 0);
}

std::vector<css3Parser::WsContext*> css3Parser::Var_Context::ws()
{
	return getRuleContexts<css3Parser::WsContext>();
}

css3Parser::WsContext* css3Parser::Var_Context::ws(size_t i)
{
	return getRuleContext<css3Parser::WsContext>(i);
}

tree::TerminalNode* css3Parser::Var_Context::Variable()
{
	return getToken(css3Parser::Variable, 0);
}

size_t css3Parser::Var_Context::getRuleIndex() const
{
	return css3Parser::RuleVar_;
}

void css3Parser::Var_Context::enterRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterVar_(this);
}

void css3Parser::Var_Context::exitRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitVar_(this);
}

css3Parser::Var_Context* css3Parser::var_()
{
	Var_Context* _localctx =
		_tracker.createInstance<Var_Context>(_ctx, getState());
	enterRule(_localctx, 118, css3Parser::RuleVar_);

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(877);
		match(css3Parser::Var);
		setState(878);
		ws();
		setState(879);
		match(css3Parser::Variable);
		setState(880);
		ws();
		setState(881);
		match(css3Parser::T__3);
		setState(882);
		ws();
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- CalcContext
//------------------------------------------------------------------

css3Parser::CalcContext::CalcContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

tree::TerminalNode* css3Parser::CalcContext::Calc()
{
	return getToken(css3Parser::Calc, 0);
}

std::vector<css3Parser::WsContext*> css3Parser::CalcContext::ws()
{
	return getRuleContexts<css3Parser::WsContext>();
}

css3Parser::WsContext* css3Parser::CalcContext::ws(size_t i)
{
	return getRuleContext<css3Parser::WsContext>(i);
}

css3Parser::CalcSumContext* css3Parser::CalcContext::calcSum()
{
	return getRuleContext<css3Parser::CalcSumContext>(0);
}

size_t css3Parser::CalcContext::getRuleIndex() const
{
	return css3Parser::RuleCalc;
}

void css3Parser::CalcContext::enterRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterCalc(this);
}

void css3Parser::CalcContext::exitRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitCalc(this);
}

css3Parser::CalcContext* css3Parser::calc()
{
	CalcContext* _localctx =
		_tracker.createInstance<CalcContext>(_ctx, getState());
	enterRule(_localctx, 120, css3Parser::RuleCalc);

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(884);
		match(css3Parser::Calc);
		setState(885);
		ws();
		setState(886);
		calcSum();
		setState(887);
		match(css3Parser::T__3);
		setState(888);
		ws();
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- CalcSumContext
//------------------------------------------------------------------

css3Parser::CalcSumContext::CalcSumContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

std::vector<css3Parser::CalcProductContext*>
css3Parser::CalcSumContext::calcProduct()
{
	return getRuleContexts<css3Parser::CalcProductContext>();
}

css3Parser::CalcProductContext* css3Parser::CalcSumContext::calcProduct(
	size_t i)
{
	return getRuleContext<css3Parser::CalcProductContext>(i);
}

std::vector<tree::TerminalNode*> css3Parser::CalcSumContext::Space()
{
	return getTokens(css3Parser::Space);
}

tree::TerminalNode* css3Parser::CalcSumContext::Space(size_t i)
{
	return getToken(css3Parser::Space, i);
}

std::vector<css3Parser::WsContext*> css3Parser::CalcSumContext::ws()
{
	return getRuleContexts<css3Parser::WsContext>();
}

css3Parser::WsContext* css3Parser::CalcSumContext::ws(size_t i)
{
	return getRuleContext<css3Parser::WsContext>(i);
}

std::vector<tree::TerminalNode*> css3Parser::CalcSumContext::Plus()
{
	return getTokens(css3Parser::Plus);
}

tree::TerminalNode* css3Parser::CalcSumContext::Plus(size_t i)
{
	return getToken(css3Parser::Plus, i);
}

std::vector<tree::TerminalNode*> css3Parser::CalcSumContext::Minus()
{
	return getTokens(css3Parser::Minus);
}

tree::TerminalNode* css3Parser::CalcSumContext::Minus(size_t i)
{
	return getToken(css3Parser::Minus, i);
}

size_t css3Parser::CalcSumContext::getRuleIndex() const
{
	return css3Parser::RuleCalcSum;
}

void css3Parser::CalcSumContext::enterRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterCalcSum(this);
}

void css3Parser::CalcSumContext::exitRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitCalcSum(this);
}

css3Parser::CalcSumContext* css3Parser::calcSum()
{
	CalcSumContext* _localctx =
		_tracker.createInstance<CalcSumContext>(_ctx, getState());
	enterRule(_localctx, 122, css3Parser::RuleCalcSum);
	size_t _la = 0;

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(890);
		calcProduct();
		setState(901);
		_errHandler->sync(this);
		_la = _input->LA(1);
		while (_la == css3Parser::Space)
		{
			setState(891);
			match(css3Parser::Space);
			setState(892);
			ws();
			setState(893);
			_la = _input->LA(1);
			if (!(_la == css3Parser::Plus

					|| _la == css3Parser::Minus))
			{
				_errHandler->recoverInline(this);
			}
			else
			{
				_errHandler->reportMatch(this);
				consume();
			}
			setState(894);
			ws();
			setState(895);
			match(css3Parser::Space);
			setState(896);
			ws();
			setState(897);
			calcProduct();
			setState(903);
			_errHandler->sync(this);
			_la = _input->LA(1);
		}
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- CalcProductContext
//------------------------------------------------------------------

css3Parser::CalcProductContext::CalcProductContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

std::vector<css3Parser::CalcValueContext*>
css3Parser::CalcProductContext::calcValue()
{
	return getRuleContexts<css3Parser::CalcValueContext>();
}

css3Parser::CalcValueContext* css3Parser::CalcProductContext::calcValue(
	size_t i)
{
	return getRuleContext<css3Parser::CalcValueContext>(i);
}

std::vector<css3Parser::WsContext*> css3Parser::CalcProductContext::ws()
{
	return getRuleContexts<css3Parser::WsContext>();
}

css3Parser::WsContext* css3Parser::CalcProductContext::ws(size_t i)
{
	return getRuleContext<css3Parser::WsContext>(i);
}

std::vector<css3Parser::NumberContext*> css3Parser::CalcProductContext::number()
{
	return getRuleContexts<css3Parser::NumberContext>();
}

css3Parser::NumberContext* css3Parser::CalcProductContext::number(size_t i)
{
	return getRuleContext<css3Parser::NumberContext>(i);
}

size_t css3Parser::CalcProductContext::getRuleIndex() const
{
	return css3Parser::RuleCalcProduct;
}

void css3Parser::CalcProductContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterCalcProduct(this);
}

void css3Parser::CalcProductContext::exitRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitCalcProduct(this);
}

css3Parser::CalcProductContext* css3Parser::calcProduct()
{
	CalcProductContext* _localctx =
		_tracker.createInstance<CalcProductContext>(_ctx, getState());
	enterRule(_localctx, 124, css3Parser::RuleCalcProduct);
	size_t _la = 0;

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(904);
		calcValue();
		setState(916);
		_errHandler->sync(this);
		_la = _input->LA(1);
		while (_la == css3Parser::T__6

			|| _la == css3Parser::T__12)
		{
			setState(914);
			_errHandler->sync(this);
			switch (_input->LA(1))
			{
			case css3Parser::T__6:
			{
				setState(905);
				match(css3Parser::T__6);
				setState(906);
				ws();
				setState(907);
				calcValue();
				break;
			}

			case css3Parser::T__12:
			{
				setState(909);
				match(css3Parser::T__12);
				setState(910);
				ws();
				setState(911);
				number();
				setState(912);
				ws();
				break;
			}

			default:
				throw NoViableAltException(this);
			}
			setState(918);
			_errHandler->sync(this);
			_la = _input->LA(1);
		}
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- CalcValueContext
//------------------------------------------------------------------

css3Parser::CalcValueContext::CalcValueContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

css3Parser::NumberContext* css3Parser::CalcValueContext::number()
{
	return getRuleContext<css3Parser::NumberContext>(0);
}

std::vector<css3Parser::WsContext*> css3Parser::CalcValueContext::ws()
{
	return getRuleContexts<css3Parser::WsContext>();
}

css3Parser::WsContext* css3Parser::CalcValueContext::ws(size_t i)
{
	return getRuleContext<css3Parser::WsContext>(i);
}

css3Parser::DimensionContext* css3Parser::CalcValueContext::dimension()
{
	return getRuleContext<css3Parser::DimensionContext>(0);
}

css3Parser::UnknownDimensionContext*
css3Parser::CalcValueContext::unknownDimension()
{
	return getRuleContext<css3Parser::UnknownDimensionContext>(0);
}

css3Parser::PercentageContext* css3Parser::CalcValueContext::percentage()
{
	return getRuleContext<css3Parser::PercentageContext>(0);
}

css3Parser::CalcSumContext* css3Parser::CalcValueContext::calcSum()
{
	return getRuleContext<css3Parser::CalcSumContext>(0);
}

size_t css3Parser::CalcValueContext::getRuleIndex() const
{
	return css3Parser::RuleCalcValue;
}

void css3Parser::CalcValueContext::enterRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterCalcValue(this);
}

void css3Parser::CalcValueContext::exitRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitCalcValue(this);
}

css3Parser::CalcValueContext* css3Parser::calcValue()
{
	CalcValueContext* _localctx =
		_tracker.createInstance<CalcValueContext>(_ctx, getState());
	enterRule(_localctx, 126, css3Parser::RuleCalcValue);

	auto onExit = finally([=] { exitRule(); });
	try
	{
		setState(937);
		_errHandler->sync(this);
		switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
			_input, 87, _ctx))
		{
		case 1:
		{
			enterOuterAlt(_localctx, 1);
			setState(919);
			number();
			setState(920);
			ws();
			break;
		}

		case 2:
		{
			enterOuterAlt(_localctx, 2);
			setState(922);
			dimension();
			setState(923);
			ws();
			break;
		}

		case 3:
		{
			enterOuterAlt(_localctx, 3);
			setState(925);
			unknownDimension();
			setState(926);
			ws();
			break;
		}

		case 4:
		{
			enterOuterAlt(_localctx, 4);
			setState(928);
			percentage();
			setState(929);
			ws();
			break;
		}

		case 5:
		{
			enterOuterAlt(_localctx, 5);
			setState(931);
			match(css3Parser::T__1);
			setState(932);
			ws();
			setState(933);
			calcSum();
			setState(934);
			match(css3Parser::T__3);
			setState(935);
			ws();
			break;
		}
		}
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- FontFaceRuleContext
//------------------------------------------------------------------

css3Parser::FontFaceRuleContext::FontFaceRuleContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

tree::TerminalNode* css3Parser::FontFaceRuleContext::FontFace()
{
	return getToken(css3Parser::FontFace, 0);
}

std::vector<css3Parser::WsContext*> css3Parser::FontFaceRuleContext::ws()
{
	return getRuleContexts<css3Parser::WsContext>();
}

css3Parser::WsContext* css3Parser::FontFaceRuleContext::ws(size_t i)
{
	return getRuleContext<css3Parser::WsContext>(i);
}

std::vector<css3Parser::FontFaceDeclarationContext*>
css3Parser::FontFaceRuleContext::fontFaceDeclaration()
{
	return getRuleContexts<css3Parser::FontFaceDeclarationContext>();
}

css3Parser::FontFaceDeclarationContext*
css3Parser::FontFaceRuleContext::fontFaceDeclaration(size_t i)
{
	return getRuleContext<css3Parser::FontFaceDeclarationContext>(i);
}

size_t css3Parser::FontFaceRuleContext::getRuleIndex() const
{
	return css3Parser::RuleFontFaceRule;
}

void css3Parser::FontFaceRuleContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterFontFaceRule(this);
}

void css3Parser::FontFaceRuleContext::exitRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitFontFaceRule(this);
}

css3Parser::FontFaceRuleContext* css3Parser::fontFaceRule()
{
	FontFaceRuleContext* _localctx =
		_tracker.createInstance<FontFaceRuleContext>(_ctx, getState());
	enterRule(_localctx, 128, css3Parser::RuleFontFaceRule);
	size_t _la = 0;

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(939);
		match(css3Parser::FontFace);
		setState(940);
		ws();
		setState(941);
		match(css3Parser::T__4);
		setState(942);
		ws();
		setState(944);
		_errHandler->sync(this);

		_la = _input->LA(1);
		if ((((_la & ~0x3fULL) == 0) &&
				((1ULL << _la) &
					((1ULL << css3Parser::T__6) | (1ULL << css3Parser::T__13) |
						(1ULL << css3Parser::MediaOnly) |
						(1ULL << css3Parser::Not) | (1ULL << css3Parser::And) |
						(1ULL << css3Parser::Or) | (1ULL << css3Parser::From) |
						(1ULL << css3Parser::To) |
						(1ULL << css3Parser::Variable) |
						(1ULL << css3Parser::Ident))) != 0))
		{
			setState(943);
			fontFaceDeclaration();
		}
		setState(953);
		_errHandler->sync(this);
		_la = _input->LA(1);
		while (_la == css3Parser::T__0)
		{
			setState(946);
			match(css3Parser::T__0);
			setState(947);
			ws();
			setState(949);
			_errHandler->sync(this);

			_la = _input->LA(1);
			if ((((_la & ~0x3fULL) == 0) &&
					((1ULL << _la) &
						((1ULL << css3Parser::T__6) |
							(1ULL << css3Parser::T__13) |
							(1ULL << css3Parser::MediaOnly) |
							(1ULL << css3Parser::Not) |
							(1ULL << css3Parser::And) |
							(1ULL << css3Parser::Or) |
							(1ULL << css3Parser::From) |
							(1ULL << css3Parser::To) |
							(1ULL << css3Parser::Variable) |
							(1ULL << css3Parser::Ident))) != 0))
			{
				setState(948);
				fontFaceDeclaration();
			}
			setState(955);
			_errHandler->sync(this);
			_la = _input->LA(1);
		}
		setState(956);
		match(css3Parser::T__5);
		setState(957);
		ws();
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- FontFaceDeclarationContext
//------------------------------------------------------------------

css3Parser::FontFaceDeclarationContext::FontFaceDeclarationContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

size_t css3Parser::FontFaceDeclarationContext::getRuleIndex() const
{
	return css3Parser::RuleFontFaceDeclaration;
}

void css3Parser::FontFaceDeclarationContext::copyFrom(
	FontFaceDeclarationContext* ctx)
{
	ParserRuleContext::copyFrom(ctx);
}

//----------------- KnownFontFaceDeclarationContext
//------------------------------------------------------------------

css3Parser::Property_Context*
css3Parser::KnownFontFaceDeclarationContext::property_()
{
	return getRuleContext<css3Parser::Property_Context>(0);
}

css3Parser::WsContext* css3Parser::KnownFontFaceDeclarationContext::ws()
{
	return getRuleContext<css3Parser::WsContext>(0);
}

css3Parser::ExprContext* css3Parser::KnownFontFaceDeclarationContext::expr()
{
	return getRuleContext<css3Parser::ExprContext>(0);
}

css3Parser::KnownFontFaceDeclarationContext::KnownFontFaceDeclarationContext(
	FontFaceDeclarationContext* ctx)
{
	copyFrom(ctx);
}

void css3Parser::KnownFontFaceDeclarationContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterKnownFontFaceDeclaration(this);
}
void css3Parser::KnownFontFaceDeclarationContext::exitRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitKnownFontFaceDeclaration(this);
}
//----------------- UnknownFontFaceDeclarationContext
//------------------------------------------------------------------

css3Parser::Property_Context*
css3Parser::UnknownFontFaceDeclarationContext::property_()
{
	return getRuleContext<css3Parser::Property_Context>(0);
}

css3Parser::WsContext* css3Parser::UnknownFontFaceDeclarationContext::ws()
{
	return getRuleContext<css3Parser::WsContext>(0);
}

css3Parser::ValueContext* css3Parser::UnknownFontFaceDeclarationContext::value()
{
	return getRuleContext<css3Parser::ValueContext>(0);
}

css3Parser::UnknownFontFaceDeclarationContext::
	UnknownFontFaceDeclarationContext(FontFaceDeclarationContext* ctx)
{
	copyFrom(ctx);
}

void css3Parser::UnknownFontFaceDeclarationContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterUnknownFontFaceDeclaration(this);
}
void css3Parser::UnknownFontFaceDeclarationContext::exitRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitUnknownFontFaceDeclaration(this);
}
css3Parser::FontFaceDeclarationContext* css3Parser::fontFaceDeclaration()
{
	FontFaceDeclarationContext* _localctx =
		_tracker.createInstance<FontFaceDeclarationContext>(_ctx, getState());
	enterRule(_localctx, 130, css3Parser::RuleFontFaceDeclaration);

	auto onExit = finally([=] { exitRule(); });
	try
	{
		setState(969);
		_errHandler->sync(this);
		switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
			_input, 91, _ctx))
		{
		case 1:
		{
			_localctx = dynamic_cast<FontFaceDeclarationContext*>(
				_tracker.createInstance<
					css3Parser::KnownFontFaceDeclarationContext>(_localctx));
			enterOuterAlt(_localctx, 1);
			setState(959);
			property_();
			setState(960);
			match(css3Parser::T__2);
			setState(961);
			ws();
			setState(962);
			expr();
			break;
		}

		case 2:
		{
			_localctx = dynamic_cast<FontFaceDeclarationContext*>(
				_tracker.createInstance<
					css3Parser::UnknownFontFaceDeclarationContext>(_localctx));
			enterOuterAlt(_localctx, 2);
			setState(964);
			property_();
			setState(965);
			match(css3Parser::T__2);
			setState(966);
			ws();
			setState(967);
			value();
			break;
		}
		}
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- KeyframesRuleContext
//------------------------------------------------------------------

css3Parser::KeyframesRuleContext::KeyframesRuleContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

tree::TerminalNode* css3Parser::KeyframesRuleContext::Keyframes()
{
	return getToken(css3Parser::Keyframes, 0);
}

std::vector<css3Parser::WsContext*> css3Parser::KeyframesRuleContext::ws()
{
	return getRuleContexts<css3Parser::WsContext>();
}

css3Parser::WsContext* css3Parser::KeyframesRuleContext::ws(size_t i)
{
	return getRuleContext<css3Parser::WsContext>(i);
}

tree::TerminalNode* css3Parser::KeyframesRuleContext::Space()
{
	return getToken(css3Parser::Space, 0);
}

css3Parser::IdentContext* css3Parser::KeyframesRuleContext::ident()
{
	return getRuleContext<css3Parser::IdentContext>(0);
}

css3Parser::KeyframesBlocksContext*
css3Parser::KeyframesRuleContext::keyframesBlocks()
{
	return getRuleContext<css3Parser::KeyframesBlocksContext>(0);
}

size_t css3Parser::KeyframesRuleContext::getRuleIndex() const
{
	return css3Parser::RuleKeyframesRule;
}

void css3Parser::KeyframesRuleContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterKeyframesRule(this);
}

void css3Parser::KeyframesRuleContext::exitRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitKeyframesRule(this);
}

css3Parser::KeyframesRuleContext* css3Parser::keyframesRule()
{
	KeyframesRuleContext* _localctx =
		_tracker.createInstance<KeyframesRuleContext>(_ctx, getState());
	enterRule(_localctx, 132, css3Parser::RuleKeyframesRule);

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(971);
		match(css3Parser::Keyframes);
		setState(972);
		ws();
		setState(973);
		match(css3Parser::Space);
		setState(974);
		ws();
		setState(975);
		ident();
		setState(976);
		ws();
		setState(977);
		match(css3Parser::T__4);
		setState(978);
		ws();
		setState(979);
		keyframesBlocks();
		setState(980);
		match(css3Parser::T__5);
		setState(981);
		ws();
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- KeyframesBlocksContext
//------------------------------------------------------------------

css3Parser::KeyframesBlocksContext::KeyframesBlocksContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

std::vector<css3Parser::KeyframeSelectorContext*>
css3Parser::KeyframesBlocksContext::keyframeSelector()
{
	return getRuleContexts<css3Parser::KeyframeSelectorContext>();
}

css3Parser::KeyframeSelectorContext*
css3Parser::KeyframesBlocksContext::keyframeSelector(size_t i)
{
	return getRuleContext<css3Parser::KeyframeSelectorContext>(i);
}

std::vector<css3Parser::WsContext*> css3Parser::KeyframesBlocksContext::ws()
{
	return getRuleContexts<css3Parser::WsContext>();
}

css3Parser::WsContext* css3Parser::KeyframesBlocksContext::ws(size_t i)
{
	return getRuleContext<css3Parser::WsContext>(i);
}

std::vector<css3Parser::DeclarationListContext*>
css3Parser::KeyframesBlocksContext::declarationList()
{
	return getRuleContexts<css3Parser::DeclarationListContext>();
}

css3Parser::DeclarationListContext*
css3Parser::KeyframesBlocksContext::declarationList(size_t i)
{
	return getRuleContext<css3Parser::DeclarationListContext>(i);
}

size_t css3Parser::KeyframesBlocksContext::getRuleIndex() const
{
	return css3Parser::RuleKeyframesBlocks;
}

void css3Parser::KeyframesBlocksContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterKeyframesBlocks(this);
}

void css3Parser::KeyframesBlocksContext::exitRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitKeyframesBlocks(this);
}

css3Parser::KeyframesBlocksContext* css3Parser::keyframesBlocks()
{
	KeyframesBlocksContext* _localctx =
		_tracker.createInstance<KeyframesBlocksContext>(_ctx, getState());
	enterRule(_localctx, 134, css3Parser::RuleKeyframesBlocks);
	size_t _la = 0;

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(994);
		_errHandler->sync(this);
		_la = _input->LA(1);
		while ((((_la & ~0x3fULL) == 0) &&
			((1ULL << _la) &
				((1ULL << css3Parser::Percentage) | (1ULL << css3Parser::From) |
					(1ULL << css3Parser::To))) != 0))
		{
			setState(983);
			keyframeSelector();
			setState(984);
			match(css3Parser::T__4);
			setState(985);
			ws();
			setState(987);
			_errHandler->sync(this);

			_la = _input->LA(1);
			if ((((_la & ~0x3fULL) == 0) &&
					((1ULL << _la) &
						((1ULL << css3Parser::T__0) |
							(1ULL << css3Parser::T__6) |
							(1ULL << css3Parser::T__13) |
							(1ULL << css3Parser::MediaOnly) |
							(1ULL << css3Parser::Not) |
							(1ULL << css3Parser::And) |
							(1ULL << css3Parser::Or) |
							(1ULL << css3Parser::From) |
							(1ULL << css3Parser::To) |
							(1ULL << css3Parser::Variable) |
							(1ULL << css3Parser::Ident))) != 0))
			{
				setState(986);
				declarationList();
			}
			setState(989);
			match(css3Parser::T__5);
			setState(990);
			ws();
			setState(996);
			_errHandler->sync(this);
			_la = _input->LA(1);
		}
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- KeyframeSelectorContext
//------------------------------------------------------------------

css3Parser::KeyframeSelectorContext::KeyframeSelectorContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

std::vector<css3Parser::WsContext*> css3Parser::KeyframeSelectorContext::ws()
{
	return getRuleContexts<css3Parser::WsContext>();
}

css3Parser::WsContext* css3Parser::KeyframeSelectorContext::ws(size_t i)
{
	return getRuleContext<css3Parser::WsContext>(i);
}

std::vector<tree::TerminalNode*> css3Parser::KeyframeSelectorContext::From()
{
	return getTokens(css3Parser::From);
}

tree::TerminalNode* css3Parser::KeyframeSelectorContext::From(size_t i)
{
	return getToken(css3Parser::From, i);
}

std::vector<tree::TerminalNode*> css3Parser::KeyframeSelectorContext::To()
{
	return getTokens(css3Parser::To);
}

tree::TerminalNode* css3Parser::KeyframeSelectorContext::To(size_t i)
{
	return getToken(css3Parser::To, i);
}

std::vector<tree::TerminalNode*>
css3Parser::KeyframeSelectorContext::Percentage()
{
	return getTokens(css3Parser::Percentage);
}

tree::TerminalNode* css3Parser::KeyframeSelectorContext::Percentage(size_t i)
{
	return getToken(css3Parser::Percentage, i);
}

std::vector<tree::TerminalNode*> css3Parser::KeyframeSelectorContext::Comma()
{
	return getTokens(css3Parser::Comma);
}

tree::TerminalNode* css3Parser::KeyframeSelectorContext::Comma(size_t i)
{
	return getToken(css3Parser::Comma, i);
}

size_t css3Parser::KeyframeSelectorContext::getRuleIndex() const
{
	return css3Parser::RuleKeyframeSelector;
}

void css3Parser::KeyframeSelectorContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterKeyframeSelector(this);
}

void css3Parser::KeyframeSelectorContext::exitRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitKeyframeSelector(this);
}

css3Parser::KeyframeSelectorContext* css3Parser::keyframeSelector()
{
	KeyframeSelectorContext* _localctx =
		_tracker.createInstance<KeyframeSelectorContext>(_ctx, getState());
	enterRule(_localctx, 136, css3Parser::RuleKeyframeSelector);
	size_t _la = 0;

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(997);
		_la = _input->LA(1);
		if (!((((_la & ~0x3fULL) == 0) &&
				((1ULL << _la) &
					((1ULL << css3Parser::Percentage) |
						(1ULL << css3Parser::From) |
						(1ULL << css3Parser::To))) != 0)))
		{
			_errHandler->recoverInline(this);
		}
		else
		{
			_errHandler->reportMatch(this);
			consume();
		}
		setState(998);
		ws();
		setState(1006);
		_errHandler->sync(this);
		_la = _input->LA(1);
		while (_la == css3Parser::Comma)
		{
			setState(999);
			match(css3Parser::Comma);
			setState(1000);
			ws();
			setState(1001);
			_la = _input->LA(1);
			if (!((((_la & ~0x3fULL) == 0) &&
					((1ULL << _la) &
						((1ULL << css3Parser::Percentage) |
							(1ULL << css3Parser::From) |
							(1ULL << css3Parser::To))) != 0)))
			{
				_errHandler->recoverInline(this);
			}
			else
			{
				_errHandler->reportMatch(this);
				consume();
			}
			setState(1002);
			ws();
			setState(1008);
			_errHandler->sync(this);
			_la = _input->LA(1);
		}
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- ViewportContext
//------------------------------------------------------------------

css3Parser::ViewportContext::ViewportContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

tree::TerminalNode* css3Parser::ViewportContext::Viewport()
{
	return getToken(css3Parser::Viewport, 0);
}

std::vector<css3Parser::WsContext*> css3Parser::ViewportContext::ws()
{
	return getRuleContexts<css3Parser::WsContext>();
}

css3Parser::WsContext* css3Parser::ViewportContext::ws(size_t i)
{
	return getRuleContext<css3Parser::WsContext>(i);
}

css3Parser::DeclarationListContext*
css3Parser::ViewportContext::declarationList()
{
	return getRuleContext<css3Parser::DeclarationListContext>(0);
}

size_t css3Parser::ViewportContext::getRuleIndex() const
{
	return css3Parser::RuleViewport;
}

void css3Parser::ViewportContext::enterRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterViewport(this);
}

void css3Parser::ViewportContext::exitRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitViewport(this);
}

css3Parser::ViewportContext* css3Parser::viewport()
{
	ViewportContext* _localctx =
		_tracker.createInstance<ViewportContext>(_ctx, getState());
	enterRule(_localctx, 138, css3Parser::RuleViewport);
	size_t _la = 0;

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(1009);
		match(css3Parser::Viewport);
		setState(1010);
		ws();
		setState(1011);
		match(css3Parser::T__4);
		setState(1012);
		ws();
		setState(1014);
		_errHandler->sync(this);

		_la = _input->LA(1);
		if ((((_la & ~0x3fULL) == 0) &&
				((1ULL << _la) &
					((1ULL << css3Parser::T__0) | (1ULL << css3Parser::T__6) |
						(1ULL << css3Parser::T__13) |
						(1ULL << css3Parser::MediaOnly) |
						(1ULL << css3Parser::Not) | (1ULL << css3Parser::And) |
						(1ULL << css3Parser::Or) | (1ULL << css3Parser::From) |
						(1ULL << css3Parser::To) |
						(1ULL << css3Parser::Variable) |
						(1ULL << css3Parser::Ident))) != 0))
		{
			setState(1013);
			declarationList();
		}
		setState(1016);
		match(css3Parser::T__5);
		setState(1017);
		ws();
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- CounterStyleContext
//------------------------------------------------------------------

css3Parser::CounterStyleContext::CounterStyleContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

tree::TerminalNode* css3Parser::CounterStyleContext::CounterStyle()
{
	return getToken(css3Parser::CounterStyle, 0);
}

std::vector<css3Parser::WsContext*> css3Parser::CounterStyleContext::ws()
{
	return getRuleContexts<css3Parser::WsContext>();
}

css3Parser::WsContext* css3Parser::CounterStyleContext::ws(size_t i)
{
	return getRuleContext<css3Parser::WsContext>(i);
}

css3Parser::IdentContext* css3Parser::CounterStyleContext::ident()
{
	return getRuleContext<css3Parser::IdentContext>(0);
}

css3Parser::DeclarationListContext*
css3Parser::CounterStyleContext::declarationList()
{
	return getRuleContext<css3Parser::DeclarationListContext>(0);
}

size_t css3Parser::CounterStyleContext::getRuleIndex() const
{
	return css3Parser::RuleCounterStyle;
}

void css3Parser::CounterStyleContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterCounterStyle(this);
}

void css3Parser::CounterStyleContext::exitRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitCounterStyle(this);
}

css3Parser::CounterStyleContext* css3Parser::counterStyle()
{
	CounterStyleContext* _localctx =
		_tracker.createInstance<CounterStyleContext>(_ctx, getState());
	enterRule(_localctx, 140, css3Parser::RuleCounterStyle);
	size_t _la = 0;

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(1019);
		match(css3Parser::CounterStyle);
		setState(1020);
		ws();
		setState(1021);
		ident();
		setState(1022);
		ws();
		setState(1023);
		match(css3Parser::T__4);
		setState(1024);
		ws();
		setState(1026);
		_errHandler->sync(this);

		_la = _input->LA(1);
		if ((((_la & ~0x3fULL) == 0) &&
				((1ULL << _la) &
					((1ULL << css3Parser::T__0) | (1ULL << css3Parser::T__6) |
						(1ULL << css3Parser::T__13) |
						(1ULL << css3Parser::MediaOnly) |
						(1ULL << css3Parser::Not) | (1ULL << css3Parser::And) |
						(1ULL << css3Parser::Or) | (1ULL << css3Parser::From) |
						(1ULL << css3Parser::To) |
						(1ULL << css3Parser::Variable) |
						(1ULL << css3Parser::Ident))) != 0))
		{
			setState(1025);
			declarationList();
		}
		setState(1028);
		match(css3Parser::T__5);
		setState(1029);
		ws();
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- FontFeatureValuesRuleContext
//------------------------------------------------------------------

css3Parser::FontFeatureValuesRuleContext::FontFeatureValuesRuleContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

tree::TerminalNode*
css3Parser::FontFeatureValuesRuleContext::FontFeatureValues()
{
	return getToken(css3Parser::FontFeatureValues, 0);
}

std::vector<css3Parser::WsContext*>
css3Parser::FontFeatureValuesRuleContext::ws()
{
	return getRuleContexts<css3Parser::WsContext>();
}

css3Parser::WsContext* css3Parser::FontFeatureValuesRuleContext::ws(size_t i)
{
	return getRuleContext<css3Parser::WsContext>(i);
}

css3Parser::FontFamilyNameListContext*
css3Parser::FontFeatureValuesRuleContext::fontFamilyNameList()
{
	return getRuleContext<css3Parser::FontFamilyNameListContext>(0);
}

std::vector<css3Parser::FeatureValueBlockContext*>
css3Parser::FontFeatureValuesRuleContext::featureValueBlock()
{
	return getRuleContexts<css3Parser::FeatureValueBlockContext>();
}

css3Parser::FeatureValueBlockContext*
css3Parser::FontFeatureValuesRuleContext::featureValueBlock(size_t i)
{
	return getRuleContext<css3Parser::FeatureValueBlockContext>(i);
}

size_t css3Parser::FontFeatureValuesRuleContext::getRuleIndex() const
{
	return css3Parser::RuleFontFeatureValuesRule;
}

void css3Parser::FontFeatureValuesRuleContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterFontFeatureValuesRule(this);
}

void css3Parser::FontFeatureValuesRuleContext::exitRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitFontFeatureValuesRule(this);
}

css3Parser::FontFeatureValuesRuleContext* css3Parser::fontFeatureValuesRule()
{
	FontFeatureValuesRuleContext* _localctx =
		_tracker.createInstance<FontFeatureValuesRuleContext>(_ctx, getState());
	enterRule(_localctx, 142, css3Parser::RuleFontFeatureValuesRule);
	size_t _la = 0;

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(1031);
		match(css3Parser::FontFeatureValues);
		setState(1032);
		ws();
		setState(1033);
		fontFamilyNameList();
		setState(1034);
		ws();
		setState(1035);
		match(css3Parser::T__4);
		setState(1036);
		ws();
		setState(1040);
		_errHandler->sync(this);
		_la = _input->LA(1);
		while (_la == css3Parser::T__14)
		{
			setState(1037);
			featureValueBlock();
			setState(1042);
			_errHandler->sync(this);
			_la = _input->LA(1);
		}
		setState(1043);
		match(css3Parser::T__5);
		setState(1044);
		ws();
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- FontFamilyNameListContext
//------------------------------------------------------------------

css3Parser::FontFamilyNameListContext::FontFamilyNameListContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

std::vector<css3Parser::FontFamilyNameContext*>
css3Parser::FontFamilyNameListContext::fontFamilyName()
{
	return getRuleContexts<css3Parser::FontFamilyNameContext>();
}

css3Parser::FontFamilyNameContext*
css3Parser::FontFamilyNameListContext::fontFamilyName(size_t i)
{
	return getRuleContext<css3Parser::FontFamilyNameContext>(i);
}

std::vector<css3Parser::WsContext*> css3Parser::FontFamilyNameListContext::ws()
{
	return getRuleContexts<css3Parser::WsContext>();
}

css3Parser::WsContext* css3Parser::FontFamilyNameListContext::ws(size_t i)
{
	return getRuleContext<css3Parser::WsContext>(i);
}

std::vector<tree::TerminalNode*> css3Parser::FontFamilyNameListContext::Comma()
{
	return getTokens(css3Parser::Comma);
}

tree::TerminalNode* css3Parser::FontFamilyNameListContext::Comma(size_t i)
{
	return getToken(css3Parser::Comma, i);
}

size_t css3Parser::FontFamilyNameListContext::getRuleIndex() const
{
	return css3Parser::RuleFontFamilyNameList;
}

void css3Parser::FontFamilyNameListContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterFontFamilyNameList(this);
}

void css3Parser::FontFamilyNameListContext::exitRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitFontFamilyNameList(this);
}

css3Parser::FontFamilyNameListContext* css3Parser::fontFamilyNameList()
{
	FontFamilyNameListContext* _localctx =
		_tracker.createInstance<FontFamilyNameListContext>(_ctx, getState());
	enterRule(_localctx, 144, css3Parser::RuleFontFamilyNameList);

	auto onExit = finally([=] { exitRule(); });
	try
	{
		size_t alt;
		enterOuterAlt(_localctx, 1);
		setState(1046);
		fontFamilyName();
		setState(1054);
		_errHandler->sync(this);
		alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
			_input, 98, _ctx);
		while (alt != 2 && alt != atn::ATN::INVALID_ALT_NUMBER)
		{
			if (alt == 1)
			{
				setState(1047);
				ws();
				setState(1048);
				match(css3Parser::Comma);
				setState(1049);
				ws();
				setState(1050);
				fontFamilyName();
			}
			setState(1056);
			_errHandler->sync(this);
			alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
				_input, 98, _ctx);
		}
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- FontFamilyNameContext
//------------------------------------------------------------------

css3Parser::FontFamilyNameContext::FontFamilyNameContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

tree::TerminalNode* css3Parser::FontFamilyNameContext::String_()
{
	return getToken(css3Parser::String_, 0);
}

std::vector<css3Parser::IdentContext*>
css3Parser::FontFamilyNameContext::ident()
{
	return getRuleContexts<css3Parser::IdentContext>();
}

css3Parser::IdentContext* css3Parser::FontFamilyNameContext::ident(size_t i)
{
	return getRuleContext<css3Parser::IdentContext>(i);
}

std::vector<css3Parser::WsContext*> css3Parser::FontFamilyNameContext::ws()
{
	return getRuleContexts<css3Parser::WsContext>();
}

css3Parser::WsContext* css3Parser::FontFamilyNameContext::ws(size_t i)
{
	return getRuleContext<css3Parser::WsContext>(i);
}

size_t css3Parser::FontFamilyNameContext::getRuleIndex() const
{
	return css3Parser::RuleFontFamilyName;
}

void css3Parser::FontFamilyNameContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterFontFamilyName(this);
}

void css3Parser::FontFamilyNameContext::exitRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitFontFamilyName(this);
}

css3Parser::FontFamilyNameContext* css3Parser::fontFamilyName()
{
	FontFamilyNameContext* _localctx =
		_tracker.createInstance<FontFamilyNameContext>(_ctx, getState());
	enterRule(_localctx, 146, css3Parser::RuleFontFamilyName);

	auto onExit = finally([=] { exitRule(); });
	try
	{
		size_t alt;
		setState(1067);
		_errHandler->sync(this);
		switch (_input->LA(1))
		{
		case css3Parser::String_:
		{
			enterOuterAlt(_localctx, 1);
			setState(1057);
			match(css3Parser::String_);
			break;
		}

		case css3Parser::MediaOnly:
		case css3Parser::Not:
		case css3Parser::And:
		case css3Parser::Or:
		case css3Parser::From:
		case css3Parser::To:
		case css3Parser::Ident:
		{
			enterOuterAlt(_localctx, 2);
			setState(1058);
			ident();
			setState(1064);
			_errHandler->sync(this);
			alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
				_input, 99, _ctx);
			while (alt != 2 && alt != atn::ATN::INVALID_ALT_NUMBER)
			{
				if (alt == 1)
				{
					setState(1059);
					ws();
					setState(1060);
					ident();
				}
				setState(1066);
				_errHandler->sync(this);
				alt =
					getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
						_input, 99, _ctx);
			}
			break;
		}

		default:
			throw NoViableAltException(this);
		}
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- FeatureValueBlockContext
//------------------------------------------------------------------

css3Parser::FeatureValueBlockContext::FeatureValueBlockContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

css3Parser::FeatureTypeContext*
css3Parser::FeatureValueBlockContext::featureType()
{
	return getRuleContext<css3Parser::FeatureTypeContext>(0);
}

std::vector<css3Parser::WsContext*> css3Parser::FeatureValueBlockContext::ws()
{
	return getRuleContexts<css3Parser::WsContext>();
}

css3Parser::WsContext* css3Parser::FeatureValueBlockContext::ws(size_t i)
{
	return getRuleContext<css3Parser::WsContext>(i);
}

std::vector<css3Parser::FeatureValueDefinitionContext*>
css3Parser::FeatureValueBlockContext::featureValueDefinition()
{
	return getRuleContexts<css3Parser::FeatureValueDefinitionContext>();
}

css3Parser::FeatureValueDefinitionContext*
css3Parser::FeatureValueBlockContext::featureValueDefinition(size_t i)
{
	return getRuleContext<css3Parser::FeatureValueDefinitionContext>(i);
}

size_t css3Parser::FeatureValueBlockContext::getRuleIndex() const
{
	return css3Parser::RuleFeatureValueBlock;
}

void css3Parser::FeatureValueBlockContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterFeatureValueBlock(this);
}

void css3Parser::FeatureValueBlockContext::exitRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitFeatureValueBlock(this);
}

css3Parser::FeatureValueBlockContext* css3Parser::featureValueBlock()
{
	FeatureValueBlockContext* _localctx =
		_tracker.createInstance<FeatureValueBlockContext>(_ctx, getState());
	enterRule(_localctx, 148, css3Parser::RuleFeatureValueBlock);
	size_t _la = 0;

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(1069);
		featureType();
		setState(1070);
		ws();
		setState(1071);
		match(css3Parser::T__4);
		setState(1072);
		ws();
		setState(1074);
		_errHandler->sync(this);

		_la = _input->LA(1);
		if ((((_la & ~0x3fULL) == 0) &&
				((1ULL << _la) &
					((1ULL << css3Parser::MediaOnly) |
						(1ULL << css3Parser::Not) | (1ULL << css3Parser::And) |
						(1ULL << css3Parser::Or) | (1ULL << css3Parser::From) |
						(1ULL << css3Parser::To) |
						(1ULL << css3Parser::Ident))) != 0))
		{
			setState(1073);
			featureValueDefinition();
		}
		setState(1084);
		_errHandler->sync(this);
		_la = _input->LA(1);
		while ((((_la & ~0x3fULL) == 0) &&
			((1ULL << _la) &
				((1ULL << css3Parser::T__0) | (1ULL << css3Parser::Comment) |
					(1ULL << css3Parser::Space))) != 0))
		{
			setState(1076);
			ws();
			setState(1077);
			match(css3Parser::T__0);
			setState(1078);
			ws();
			setState(1080);
			_errHandler->sync(this);

			_la = _input->LA(1);
			if ((((_la & ~0x3fULL) == 0) &&
					((1ULL << _la) &
						((1ULL << css3Parser::MediaOnly) |
							(1ULL << css3Parser::Not) |
							(1ULL << css3Parser::And) |
							(1ULL << css3Parser::Or) |
							(1ULL << css3Parser::From) |
							(1ULL << css3Parser::To) |
							(1ULL << css3Parser::Ident))) != 0))
			{
				setState(1079);
				featureValueDefinition();
			}
			setState(1086);
			_errHandler->sync(this);
			_la = _input->LA(1);
		}
		setState(1087);
		match(css3Parser::T__5);
		setState(1088);
		ws();
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- FeatureTypeContext
//------------------------------------------------------------------

css3Parser::FeatureTypeContext::FeatureTypeContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

css3Parser::AtKeywordContext* css3Parser::FeatureTypeContext::atKeyword()
{
	return getRuleContext<css3Parser::AtKeywordContext>(0);
}

size_t css3Parser::FeatureTypeContext::getRuleIndex() const
{
	return css3Parser::RuleFeatureType;
}

void css3Parser::FeatureTypeContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterFeatureType(this);
}

void css3Parser::FeatureTypeContext::exitRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitFeatureType(this);
}

css3Parser::FeatureTypeContext* css3Parser::featureType()
{
	FeatureTypeContext* _localctx =
		_tracker.createInstance<FeatureTypeContext>(_ctx, getState());
	enterRule(_localctx, 150, css3Parser::RuleFeatureType);

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(1090);
		atKeyword();
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- FeatureValueDefinitionContext
//------------------------------------------------------------------

css3Parser::FeatureValueDefinitionContext::FeatureValueDefinitionContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

css3Parser::IdentContext* css3Parser::FeatureValueDefinitionContext::ident()
{
	return getRuleContext<css3Parser::IdentContext>(0);
}

std::vector<css3Parser::WsContext*>
css3Parser::FeatureValueDefinitionContext::ws()
{
	return getRuleContexts<css3Parser::WsContext>();
}

css3Parser::WsContext* css3Parser::FeatureValueDefinitionContext::ws(size_t i)
{
	return getRuleContext<css3Parser::WsContext>(i);
}

std::vector<css3Parser::NumberContext*>
css3Parser::FeatureValueDefinitionContext::number()
{
	return getRuleContexts<css3Parser::NumberContext>();
}

css3Parser::NumberContext* css3Parser::FeatureValueDefinitionContext::number(
	size_t i)
{
	return getRuleContext<css3Parser::NumberContext>(i);
}

size_t css3Parser::FeatureValueDefinitionContext::getRuleIndex() const
{
	return css3Parser::RuleFeatureValueDefinition;
}

void css3Parser::FeatureValueDefinitionContext::enterRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterFeatureValueDefinition(this);
}

void css3Parser::FeatureValueDefinitionContext::exitRule(
	tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitFeatureValueDefinition(this);
}

css3Parser::FeatureValueDefinitionContext* css3Parser::featureValueDefinition()
{
	FeatureValueDefinitionContext* _localctx =
		_tracker.createInstance<FeatureValueDefinitionContext>(
			_ctx, getState());
	enterRule(_localctx, 152, css3Parser::RuleFeatureValueDefinition);

	auto onExit = finally([=] { exitRule(); });
	try
	{
		size_t alt;
		enterOuterAlt(_localctx, 1);
		setState(1092);
		ident();
		setState(1093);
		ws();
		setState(1094);
		match(css3Parser::T__2);
		setState(1095);
		ws();
		setState(1096);
		number();
		setState(1102);
		_errHandler->sync(this);
		alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
			_input, 104, _ctx);
		while (alt != 2 && alt != atn::ATN::INVALID_ALT_NUMBER)
		{
			if (alt == 1)
			{
				setState(1097);
				ws();
				setState(1098);
				number();
			}
			setState(1104);
			_errHandler->sync(this);
			alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
				_input, 104, _ctx);
		}
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- IdentContext
//------------------------------------------------------------------

css3Parser::IdentContext::IdentContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

tree::TerminalNode* css3Parser::IdentContext::Ident()
{
	return getToken(css3Parser::Ident, 0);
}

tree::TerminalNode* css3Parser::IdentContext::MediaOnly()
{
	return getToken(css3Parser::MediaOnly, 0);
}

tree::TerminalNode* css3Parser::IdentContext::Not()
{
	return getToken(css3Parser::Not, 0);
}

tree::TerminalNode* css3Parser::IdentContext::And()
{
	return getToken(css3Parser::And, 0);
}

tree::TerminalNode* css3Parser::IdentContext::Or()
{
	return getToken(css3Parser::Or, 0);
}

tree::TerminalNode* css3Parser::IdentContext::From()
{
	return getToken(css3Parser::From, 0);
}

tree::TerminalNode* css3Parser::IdentContext::To()
{
	return getToken(css3Parser::To, 0);
}

size_t css3Parser::IdentContext::getRuleIndex() const
{
	return css3Parser::RuleIdent;
}

void css3Parser::IdentContext::enterRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterIdent(this);
}

void css3Parser::IdentContext::exitRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitIdent(this);
}

css3Parser::IdentContext* css3Parser::ident()
{
	IdentContext* _localctx =
		_tracker.createInstance<IdentContext>(_ctx, getState());
	enterRule(_localctx, 154, css3Parser::RuleIdent);
	size_t _la = 0;

	auto onExit = finally([=] { exitRule(); });
	try
	{
		enterOuterAlt(_localctx, 1);
		setState(1105);
		_la = _input->LA(1);
		if (!((((_la & ~0x3fULL) == 0) &&
				((1ULL << _la) &
					((1ULL << css3Parser::MediaOnly) |
						(1ULL << css3Parser::Not) | (1ULL << css3Parser::And) |
						(1ULL << css3Parser::Or) | (1ULL << css3Parser::From) |
						(1ULL << css3Parser::To) |
						(1ULL << css3Parser::Ident))) != 0)))
		{
			_errHandler->recoverInline(this);
		}
		else
		{
			_errHandler->reportMatch(this);
			consume();
		}
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

//----------------- WsContext
//------------------------------------------------------------------

css3Parser::WsContext::WsContext(
	ParserRuleContext* parent, size_t invokingState) :
	ParserRuleContext(parent, invokingState)
{
}

std::vector<tree::TerminalNode*> css3Parser::WsContext::Comment()
{
	return getTokens(css3Parser::Comment);
}

tree::TerminalNode* css3Parser::WsContext::Comment(size_t i)
{
	return getToken(css3Parser::Comment, i);
}

std::vector<tree::TerminalNode*> css3Parser::WsContext::Space()
{
	return getTokens(css3Parser::Space);
}

tree::TerminalNode* css3Parser::WsContext::Space(size_t i)
{
	return getToken(css3Parser::Space, i);
}

size_t css3Parser::WsContext::getRuleIndex() const
{
	return css3Parser::RuleWs;
}

void css3Parser::WsContext::enterRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->enterWs(this);
}

void css3Parser::WsContext::exitRule(tree::ParseTreeListener* listener)
{
	auto parserListener = dynamic_cast<css3Listener*>(listener);
	if (parserListener != nullptr)
		parserListener->exitWs(this);
}

css3Parser::WsContext* css3Parser::ws()
{
	WsContext* _localctx = _tracker.createInstance<WsContext>(_ctx, getState());
	enterRule(_localctx, 156, css3Parser::RuleWs);
	size_t _la = 0;

	auto onExit = finally([=] { exitRule(); });
	try
	{
		size_t alt;
		enterOuterAlt(_localctx, 1);
		setState(1110);
		_errHandler->sync(this);
		alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
			_input, 105, _ctx);
		while (alt != 2 && alt != atn::ATN::INVALID_ALT_NUMBER)
		{
			if (alt == 1)
			{
				setState(1107);
				_la = _input->LA(1);
				if (!(_la == css3Parser::Comment

						|| _la == css3Parser::Space))
				{
					_errHandler->recoverInline(this);
				}
				else
				{
					_errHandler->reportMatch(this);
					consume();
				}
			}
			setState(1112);
			_errHandler->sync(this);
			alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
				_input, 105, _ctx);
		}
	}
	catch (RecognitionException& e)
	{
		_errHandler->reportError(this, e);
		_localctx->exception = std::current_exception();
		_errHandler->recover(this, _localctx->exception);
	}

	return _localctx;
}

// Static vars and initialization.
std::vector<dfa::DFA> css3Parser::_decisionToDFA;
atn::PredictionContextCache css3Parser::_sharedContextCache;

// We own the ATN which in turn owns the ATN states.
atn::ATN css3Parser::_atn;
std::vector<uint16_t> css3Parser::_serializedATN;

std::vector<std::string> css3Parser::_ruleNames = {"stylesheet", "charset",
	"imports", "namespace_", "namespacePrefix", "media", "mediaQueryList",
	"mediaQuery", "mediaType", "mediaExpression", "mediaFeature", "page",
	"pseudoPage", "selectorGroup", "selector", "combinator",
	"simpleSelectorSequence", "typeSelector", "typeNamespacePrefix",
	"elementName", "universal", "className", "attrib", "pseudo",
	"functionalPseudo", "expression", "negation", "negationArg", "operator_",
	"property_", "ruleset", "declarationList", "declaration", "prio", "value",
	"expr", "term", "function_", "dxImageTransform", "hexcolor", "number",
	"percentage", "dimension", "unknownDimension", "any_", "atRule",
	"atKeyword", "unused", "block", "nestedStatement", "groupRuleBody",
	"supportsRule", "supportsCondition", "supportsConditionInParens",
	"supportsNegation", "supportsConjunction", "supportsDisjunction",
	"supportsDeclarationCondition", "generalEnclosed", "var_", "calc",
	"calcSum", "calcProduct", "calcValue", "fontFaceRule",
	"fontFaceDeclaration", "keyframesRule", "keyframesBlocks",
	"keyframeSelector", "viewport", "counterStyle", "fontFeatureValuesRule",
	"fontFamilyNameList", "fontFamilyName", "featureValueBlock", "featureType",
	"featureValueDefinition", "ident", "ws"};

std::vector<std::string> css3Parser::_literalNames = {"", "';'", "'('", "':'",
	"')'", "'{'", "'}'", "'*'", "'|'", "'.'", "'['", "'='", "']'", "'/'", "'_'",
	"'@'", "", "", "'<!--'", "'-->'", "'~='", "'|='", "", "", "", "", "",
	"'@charset '", "", "", "", "", "", "", "", "", "", "'+'", "'-'", "'>'",
	"','", "'~'", "", "", "", "'^='", "'$='", "'*='", "", "", "", "", "", "",
	"'calc('", "", "", "", "", "", "'var('"};

std::vector<std::string> css3Parser::_symbolicNames = {"", "", "", "", "", "",
	"", "", "", "", "", "", "", "", "", "", "Comment", "Space", "Cdo", "Cdc",
	"Includes", "DashMatch", "Hash", "Import", "Page", "Media", "Namespace",
	"Charset", "Important", "Percentage", "Uri", "UnicodeRange", "MediaOnly",
	"Not", "And", "Dimension", "UnknownDimension", "Plus", "Minus", "Greater",
	"Comma", "Tilde", "PseudoNot", "Number", "String_", "PrefixMatch",
	"SuffixMatch", "SubstringMatch", "FontFace", "Supports", "Or", "Keyframes",
	"From", "To", "Calc", "Viewport", "CounterStyle", "FontFeatureValues",
	"DxImageTransform", "Variable", "Var", "Ident", "Function_"};

dfa::Vocabulary css3Parser::_vocabulary(_literalNames, _symbolicNames);

std::vector<std::string> css3Parser::_tokenNames;

css3Parser::Initializer::Initializer()
{
	for (size_t i = 0; i < _symbolicNames.size(); ++i)
	{
		std::string name = _vocabulary.getLiteralName(i);
		if (name.empty())
		{
			name = _vocabulary.getSymbolicName(i);
		}

		if (name.empty())
		{
			_tokenNames.push_back("<INVALID>");
		}
		else
		{
			_tokenNames.push_back(name);
		}
	}

	_serializedATN = {
		0x3,
		0x608b,
		0xa72a,
		0x8133,
		0xb9ed,
		0x417c,
		0x3be7,
		0x7786,
		0x5964,
		0x3,
		0x40,
		0x45c,
		0x4,
		0x2,
		0x9,
		0x2,
		0x4,
		0x3,
		0x9,
		0x3,
		0x4,
		0x4,
		0x9,
		0x4,
		0x4,
		0x5,
		0x9,
		0x5,
		0x4,
		0x6,
		0x9,
		0x6,
		0x4,
		0x7,
		0x9,
		0x7,
		0x4,
		0x8,
		0x9,
		0x8,
		0x4,
		0x9,
		0x9,
		0x9,
		0x4,
		0xa,
		0x9,
		0xa,
		0x4,
		0xb,
		0x9,
		0xb,
		0x4,
		0xc,
		0x9,
		0xc,
		0x4,
		0xd,
		0x9,
		0xd,
		0x4,
		0xe,
		0x9,
		0xe,
		0x4,
		0xf,
		0x9,
		0xf,
		0x4,
		0x10,
		0x9,
		0x10,
		0x4,
		0x11,
		0x9,
		0x11,
		0x4,
		0x12,
		0x9,
		0x12,
		0x4,
		0x13,
		0x9,
		0x13,
		0x4,
		0x14,
		0x9,
		0x14,
		0x4,
		0x15,
		0x9,
		0x15,
		0x4,
		0x16,
		0x9,
		0x16,
		0x4,
		0x17,
		0x9,
		0x17,
		0x4,
		0x18,
		0x9,
		0x18,
		0x4,
		0x19,
		0x9,
		0x19,
		0x4,
		0x1a,
		0x9,
		0x1a,
		0x4,
		0x1b,
		0x9,
		0x1b,
		0x4,
		0x1c,
		0x9,
		0x1c,
		0x4,
		0x1d,
		0x9,
		0x1d,
		0x4,
		0x1e,
		0x9,
		0x1e,
		0x4,
		0x1f,
		0x9,
		0x1f,
		0x4,
		0x20,
		0x9,
		0x20,
		0x4,
		0x21,
		0x9,
		0x21,
		0x4,
		0x22,
		0x9,
		0x22,
		0x4,
		0x23,
		0x9,
		0x23,
		0x4,
		0x24,
		0x9,
		0x24,
		0x4,
		0x25,
		0x9,
		0x25,
		0x4,
		0x26,
		0x9,
		0x26,
		0x4,
		0x27,
		0x9,
		0x27,
		0x4,
		0x28,
		0x9,
		0x28,
		0x4,
		0x29,
		0x9,
		0x29,
		0x4,
		0x2a,
		0x9,
		0x2a,
		0x4,
		0x2b,
		0x9,
		0x2b,
		0x4,
		0x2c,
		0x9,
		0x2c,
		0x4,
		0x2d,
		0x9,
		0x2d,
		0x4,
		0x2e,
		0x9,
		0x2e,
		0x4,
		0x2f,
		0x9,
		0x2f,
		0x4,
		0x30,
		0x9,
		0x30,
		0x4,
		0x31,
		0x9,
		0x31,
		0x4,
		0x32,
		0x9,
		0x32,
		0x4,
		0x33,
		0x9,
		0x33,
		0x4,
		0x34,
		0x9,
		0x34,
		0x4,
		0x35,
		0x9,
		0x35,
		0x4,
		0x36,
		0x9,
		0x36,
		0x4,
		0x37,
		0x9,
		0x37,
		0x4,
		0x38,
		0x9,
		0x38,
		0x4,
		0x39,
		0x9,
		0x39,
		0x4,
		0x3a,
		0x9,
		0x3a,
		0x4,
		0x3b,
		0x9,
		0x3b,
		0x4,
		0x3c,
		0x9,
		0x3c,
		0x4,
		0x3d,
		0x9,
		0x3d,
		0x4,
		0x3e,
		0x9,
		0x3e,
		0x4,
		0x3f,
		0x9,
		0x3f,
		0x4,
		0x40,
		0x9,
		0x40,
		0x4,
		0x41,
		0x9,
		0x41,
		0x4,
		0x42,
		0x9,
		0x42,
		0x4,
		0x43,
		0x9,
		0x43,
		0x4,
		0x44,
		0x9,
		0x44,
		0x4,
		0x45,
		0x9,
		0x45,
		0x4,
		0x46,
		0x9,
		0x46,
		0x4,
		0x47,
		0x9,
		0x47,
		0x4,
		0x48,
		0x9,
		0x48,
		0x4,
		0x49,
		0x9,
		0x49,
		0x4,
		0x4a,
		0x9,
		0x4a,
		0x4,
		0x4b,
		0x9,
		0x4b,
		0x4,
		0x4c,
		0x9,
		0x4c,
		0x4,
		0x4d,
		0x9,
		0x4d,
		0x4,
		0x4e,
		0x9,
		0x4e,
		0x4,
		0x4f,
		0x9,
		0x4f,
		0x4,
		0x50,
		0x9,
		0x50,
		0x3,
		0x2,
		0x3,
		0x2,
		0x3,
		0x2,
		0x7,
		0x2,
		0xa4,
		0xa,
		0x2,
		0xc,
		0x2,
		0xe,
		0x2,
		0xa7,
		0xb,
		0x2,
		0x7,
		0x2,
		0xa9,
		0xa,
		0x2,
		0xc,
		0x2,
		0xe,
		0x2,
		0xac,
		0xb,
		0x2,
		0x3,
		0x2,
		0x3,
		0x2,
		0x7,
		0x2,
		0xb0,
		0xa,
		0x2,
		0xc,
		0x2,
		0xe,
		0x2,
		0xb3,
		0xb,
		0x2,
		0x7,
		0x2,
		0xb5,
		0xa,
		0x2,
		0xc,
		0x2,
		0xe,
		0x2,
		0xb8,
		0xb,
		0x2,
		0x3,
		0x2,
		0x3,
		0x2,
		0x7,
		0x2,
		0xbc,
		0xa,
		0x2,
		0xc,
		0x2,
		0xe,
		0x2,
		0xbf,
		0xb,
		0x2,
		0x7,
		0x2,
		0xc1,
		0xa,
		0x2,
		0xc,
		0x2,
		0xe,
		0x2,
		0xc4,
		0xb,
		0x2,
		0x3,
		0x2,
		0x3,
		0x2,
		0x7,
		0x2,
		0xc8,
		0xa,
		0x2,
		0xc,
		0x2,
		0xe,
		0x2,
		0xcb,
		0xb,
		0x2,
		0x7,
		0x2,
		0xcd,
		0xa,
		0x2,
		0xc,
		0x2,
		0xe,
		0x2,
		0xd0,
		0xb,
		0x2,
		0x3,
		0x2,
		0x3,
		0x2,
		0x3,
		0x3,
		0x3,
		0x3,
		0x3,
		0x3,
		0x3,
		0x3,
		0x3,
		0x3,
		0x3,
		0x3,
		0x3,
		0x3,
		0x3,
		0x3,
		0x3,
		0x3,
		0x3,
		0x3,
		0x3,
		0x3,
		0x3,
		0x3,
		0x5,
		0x3,
		0xe0,
		0xa,
		0x3,
		0x3,
		0x4,
		0x3,
		0x4,
		0x3,
		0x4,
		0x3,
		0x4,
		0x3,
		0x4,
		0x3,
		0x4,
		0x3,
		0x4,
		0x3,
		0x4,
		0x3,
		0x4,
		0x3,
		0x4,
		0x3,
		0x4,
		0x3,
		0x4,
		0x3,
		0x4,
		0x3,
		0x4,
		0x3,
		0x4,
		0x3,
		0x4,
		0x3,
		0x4,
		0x3,
		0x4,
		0x3,
		0x4,
		0x3,
		0x4,
		0x3,
		0x4,
		0x3,
		0x4,
		0x3,
		0x4,
		0x3,
		0x4,
		0x3,
		0x4,
		0x3,
		0x4,
		0x5,
		0x4,
		0xfc,
		0xa,
		0x4,
		0x3,
		0x5,
		0x3,
		0x5,
		0x3,
		0x5,
		0x3,
		0x5,
		0x3,
		0x5,
		0x5,
		0x5,
		0x103,
		0xa,
		0x5,
		0x3,
		0x5,
		0x3,
		0x5,
		0x3,
		0x5,
		0x3,
		0x5,
		0x3,
		0x5,
		0x3,
		0x5,
		0x3,
		0x5,
		0x3,
		0x5,
		0x3,
		0x5,
		0x3,
		0x5,
		0x5,
		0x5,
		0x10f,
		0xa,
		0x5,
		0x3,
		0x5,
		0x3,
		0x5,
		0x3,
		0x5,
		0x5,
		0x5,
		0x114,
		0xa,
		0x5,
		0x3,
		0x6,
		0x3,
		0x6,
		0x3,
		0x7,
		0x3,
		0x7,
		0x3,
		0x7,
		0x3,
		0x7,
		0x3,
		0x7,
		0x3,
		0x7,
		0x3,
		0x8,
		0x3,
		0x8,
		0x3,
		0x8,
		0x3,
		0x8,
		0x3,
		0x8,
		0x7,
		0x8,
		0x123,
		0xa,
		0x8,
		0xc,
		0x8,
		0xe,
		0x8,
		0x126,
		0xb,
		0x8,
		0x5,
		0x8,
		0x128,
		0xa,
		0x8,
		0x3,
		0x8,
		0x3,
		0x8,
		0x3,
		0x9,
		0x5,
		0x9,
		0x12d,
		0xa,
		0x9,
		0x3,
		0x9,
		0x3,
		0x9,
		0x3,
		0x9,
		0x3,
		0x9,
		0x3,
		0x9,
		0x3,
		0x9,
		0x3,
		0x9,
		0x7,
		0x9,
		0x136,
		0xa,
		0x9,
		0xc,
		0x9,
		0xe,
		0x9,
		0x139,
		0xb,
		0x9,
		0x3,
		0x9,
		0x3,
		0x9,
		0x3,
		0x9,
		0x3,
		0x9,
		0x3,
		0x9,
		0x7,
		0x9,
		0x140,
		0xa,
		0x9,
		0xc,
		0x9,
		0xe,
		0x9,
		0x143,
		0xb,
		0x9,
		0x5,
		0x9,
		0x145,
		0xa,
		0x9,
		0x3,
		0xa,
		0x3,
		0xa,
		0x3,
		0xb,
		0x3,
		0xb,
		0x3,
		0xb,
		0x3,
		0xb,
		0x3,
		0xb,
		0x3,
		0xb,
		0x3,
		0xb,
		0x5,
		0xb,
		0x150,
		0xa,
		0xb,
		0x3,
		0xb,
		0x3,
		0xb,
		0x3,
		0xb,
		0x3,
		0xc,
		0x3,
		0xc,
		0x3,
		0xc,
		0x3,
		0xd,
		0x3,
		0xd,
		0x3,
		0xd,
		0x5,
		0xd,
		0x15b,
		0xa,
		0xd,
		0x3,
		0xd,
		0x3,
		0xd,
		0x3,
		0xd,
		0x5,
		0xd,
		0x160,
		0xa,
		0xd,
		0x3,
		0xd,
		0x3,
		0xd,
		0x3,
		0xd,
		0x5,
		0xd,
		0x165,
		0xa,
		0xd,
		0x7,
		0xd,
		0x167,
		0xa,
		0xd,
		0xc,
		0xd,
		0xe,
		0xd,
		0x16a,
		0xb,
		0xd,
		0x3,
		0xd,
		0x3,
		0xd,
		0x3,
		0xd,
		0x3,
		0xe,
		0x3,
		0xe,
		0x3,
		0xe,
		0x3,
		0xe,
		0x3,
		0xf,
		0x3,
		0xf,
		0x3,
		0xf,
		0x3,
		0xf,
		0x3,
		0xf,
		0x7,
		0xf,
		0x178,
		0xa,
		0xf,
		0xc,
		0xf,
		0xe,
		0xf,
		0x17b,
		0xb,
		0xf,
		0x3,
		0x10,
		0x3,
		0x10,
		0x3,
		0x10,
		0x3,
		0x10,
		0x3,
		0x10,
		0x3,
		0x10,
		0x7,
		0x10,
		0x183,
		0xa,
		0x10,
		0xc,
		0x10,
		0xe,
		0x10,
		0x186,
		0xb,
		0x10,
		0x3,
		0x11,
		0x3,
		0x11,
		0x3,
		0x11,
		0x3,
		0x11,
		0x3,
		0x11,
		0x3,
		0x11,
		0x3,
		0x11,
		0x3,
		0x11,
		0x5,
		0x11,
		0x190,
		0xa,
		0x11,
		0x3,
		0x12,
		0x3,
		0x12,
		0x5,
		0x12,
		0x194,
		0xa,
		0x12,
		0x3,
		0x12,
		0x3,
		0x12,
		0x3,
		0x12,
		0x3,
		0x12,
		0x3,
		0x12,
		0x7,
		0x12,
		0x19b,
		0xa,
		0x12,
		0xc,
		0x12,
		0xe,
		0x12,
		0x19e,
		0xb,
		0x12,
		0x3,
		0x12,
		0x3,
		0x12,
		0x3,
		0x12,
		0x3,
		0x12,
		0x3,
		0x12,
		0x6,
		0x12,
		0x1a5,
		0xa,
		0x12,
		0xd,
		0x12,
		0xe,
		0x12,
		0x1a6,
		0x5,
		0x12,
		0x1a9,
		0xa,
		0x12,
		0x3,
		0x13,
		0x5,
		0x13,
		0x1ac,
		0xa,
		0x13,
		0x3,
		0x13,
		0x3,
		0x13,
		0x3,
		0x14,
		0x3,
		0x14,
		0x5,
		0x14,
		0x1b2,
		0xa,
		0x14,
		0x3,
		0x14,
		0x3,
		0x14,
		0x3,
		0x15,
		0x3,
		0x15,
		0x3,
		0x16,
		0x5,
		0x16,
		0x1b9,
		0xa,
		0x16,
		0x3,
		0x16,
		0x3,
		0x16,
		0x3,
		0x17,
		0x3,
		0x17,
		0x3,
		0x17,
		0x3,
		0x18,
		0x3,
		0x18,
		0x3,
		0x18,
		0x5,
		0x18,
		0x1c3,
		0xa,
		0x18,
		0x3,
		0x18,
		0x3,
		0x18,
		0x3,
		0x18,
		0x3,
		0x18,
		0x3,
		0x18,
		0x3,
		0x18,
		0x5,
		0x18,
		0x1cb,
		0xa,
		0x18,
		0x3,
		0x18,
		0x3,
		0x18,
		0x5,
		0x18,
		0x1cf,
		0xa,
		0x18,
		0x3,
		0x18,
		0x3,
		0x18,
		0x3,
		0x19,
		0x3,
		0x19,
		0x5,
		0x19,
		0x1d5,
		0xa,
		0x19,
		0x3,
		0x19,
		0x3,
		0x19,
		0x5,
		0x19,
		0x1d9,
		0xa,
		0x19,
		0x3,
		0x1a,
		0x3,
		0x1a,
		0x3,
		0x1a,
		0x3,
		0x1a,
		0x3,
		0x1a,
		0x3,
		0x1b,
		0x3,
		0x1b,
		0x3,
		0x1b,
		0x3,
		0x1b,
		0x3,
		0x1b,
		0x3,
		0x1b,
		0x3,
		0x1b,
		0x5,
		0x1b,
		0x1e7,
		0xa,
		0x1b,
		0x3,
		0x1b,
		0x6,
		0x1b,
		0x1ea,
		0xa,
		0x1b,
		0xd,
		0x1b,
		0xe,
		0x1b,
		0x1eb,
		0x3,
		0x1c,
		0x3,
		0x1c,
		0x3,
		0x1c,
		0x3,
		0x1c,
		0x3,
		0x1c,
		0x3,
		0x1c,
		0x3,
		0x1d,
		0x3,
		0x1d,
		0x3,
		0x1d,
		0x3,
		0x1d,
		0x3,
		0x1d,
		0x3,
		0x1d,
		0x5,
		0x1d,
		0x1fa,
		0xa,
		0x1d,
		0x3,
		0x1e,
		0x3,
		0x1e,
		0x3,
		0x1e,
		0x3,
		0x1e,
		0x3,
		0x1e,
		0x3,
		0x1e,
		0x3,
		0x1e,
		0x3,
		0x1e,
		0x5,
		0x1e,
		0x204,
		0xa,
		0x1e,
		0x3,
		0x1f,
		0x3,
		0x1f,
		0x3,
		0x1f,
		0x3,
		0x1f,
		0x3,
		0x1f,
		0x3,
		0x1f,
		0x3,
		0x1f,
		0x3,
		0x1f,
		0x3,
		0x1f,
		0x5,
		0x1f,
		0x20f,
		0xa,
		0x1f,
		0x3,
		0x20,
		0x3,
		0x20,
		0x3,
		0x20,
		0x3,
		0x20,
		0x5,
		0x20,
		0x215,
		0xa,
		0x20,
		0x3,
		0x20,
		0x3,
		0x20,
		0x3,
		0x20,
		0x3,
		0x20,
		0x7,
		0x20,
		0x21b,
		0xa,
		0x20,
		0xc,
		0x20,
		0xe,
		0x20,
		0x21e,
		0xb,
		0x20,
		0x3,
		0x20,
		0x3,
		0x20,
		0x3,
		0x20,
		0x5,
		0x20,
		0x223,
		0xa,
		0x20,
		0x3,
		0x20,
		0x3,
		0x20,
		0x3,
		0x20,
		0x5,
		0x20,
		0x228,
		0xa,
		0x20,
		0x3,
		0x21,
		0x3,
		0x21,
		0x7,
		0x21,
		0x22c,
		0xa,
		0x21,
		0xc,
		0x21,
		0xe,
		0x21,
		0x22f,
		0xb,
		0x21,
		0x3,
		0x21,
		0x3,
		0x21,
		0x3,
		0x21,
		0x3,
		0x21,
		0x3,
		0x21,
		0x5,
		0x21,
		0x236,
		0xa,
		0x21,
		0x7,
		0x21,
		0x238,
		0xa,
		0x21,
		0xc,
		0x21,
		0xe,
		0x21,
		0x23b,
		0xb,
		0x21,
		0x3,
		0x22,
		0x3,
		0x22,
		0x3,
		0x22,
		0x3,
		0x22,
		0x3,
		0x22,
		0x5,
		0x22,
		0x242,
		0xa,
		0x22,
		0x3,
		0x22,
		0x3,
		0x22,
		0x3,
		0x22,
		0x3,
		0x22,
		0x3,
		0x22,
		0x5,
		0x22,
		0x249,
		0xa,
		0x22,
		0x3,
		0x23,
		0x3,
		0x23,
		0x3,
		0x23,
		0x3,
		0x24,
		0x3,
		0x24,
		0x3,
		0x24,
		0x3,
		0x24,
		0x3,
		0x24,
		0x6,
		0x24,
		0x253,
		0xa,
		0x24,
		0xd,
		0x24,
		0xe,
		0x24,
		0x254,
		0x3,
		0x25,
		0x3,
		0x25,
		0x5,
		0x25,
		0x259,
		0xa,
		0x25,
		0x3,
		0x25,
		0x7,
		0x25,
		0x25c,
		0xa,
		0x25,
		0xc,
		0x25,
		0xe,
		0x25,
		0x25f,
		0xb,
		0x25,
		0x3,
		0x26,
		0x3,
		0x26,
		0x3,
		0x26,
		0x3,
		0x26,
		0x3,
		0x26,
		0x3,
		0x26,
		0x3,
		0x26,
		0x3,
		0x26,
		0x3,
		0x26,
		0x3,
		0x26,
		0x3,
		0x26,
		0x3,
		0x26,
		0x3,
		0x26,
		0x3,
		0x26,
		0x3,
		0x26,
		0x3,
		0x26,
		0x3,
		0x26,
		0x3,
		0x26,
		0x3,
		0x26,
		0x3,
		0x26,
		0x3,
		0x26,
		0x3,
		0x26,
		0x3,
		0x26,
		0x3,
		0x26,
		0x3,
		0x26,
		0x3,
		0x26,
		0x5,
		0x26,
		0x27b,
		0xa,
		0x26,
		0x3,
		0x27,
		0x3,
		0x27,
		0x3,
		0x27,
		0x3,
		0x27,
		0x3,
		0x27,
		0x3,
		0x27,
		0x3,
		0x28,
		0x3,
		0x28,
		0x3,
		0x28,
		0x3,
		0x28,
		0x3,
		0x28,
		0x3,
		0x28,
		0x3,
		0x29,
		0x3,
		0x29,
		0x3,
		0x29,
		0x3,
		0x2a,
		0x5,
		0x2a,
		0x28d,
		0xa,
		0x2a,
		0x3,
		0x2a,
		0x3,
		0x2a,
		0x3,
		0x2b,
		0x5,
		0x2b,
		0x292,
		0xa,
		0x2b,
		0x3,
		0x2b,
		0x3,
		0x2b,
		0x3,
		0x2c,
		0x5,
		0x2c,
		0x297,
		0xa,
		0x2c,
		0x3,
		0x2c,
		0x3,
		0x2c,
		0x3,
		0x2d,
		0x5,
		0x2d,
		0x29c,
		0xa,
		0x2d,
		0x3,
		0x2d,
		0x3,
		0x2d,
		0x3,
		0x2e,
		0x3,
		0x2e,
		0x3,
		0x2e,
		0x3,
		0x2e,
		0x3,
		0x2e,
		0x3,
		0x2e,
		0x3,
		0x2e,
		0x3,
		0x2e,
		0x3,
		0x2e,
		0x3,
		0x2e,
		0x3,
		0x2e,
		0x3,
		0x2e,
		0x3,
		0x2e,
		0x3,
		0x2e,
		0x3,
		0x2e,
		0x3,
		0x2e,
		0x3,
		0x2e,
		0x3,
		0x2e,
		0x3,
		0x2e,
		0x3,
		0x2e,
		0x3,
		0x2e,
		0x3,
		0x2e,
		0x3,
		0x2e,
		0x3,
		0x2e,
		0x3,
		0x2e,
		0x3,
		0x2e,
		0x3,
		0x2e,
		0x3,
		0x2e,
		0x3,
		0x2e,
		0x3,
		0x2e,
		0x3,
		0x2e,
		0x3,
		0x2e,
		0x3,
		0x2e,
		0x7,
		0x2e,
		0x2c1,
		0xa,
		0x2e,
		0xc,
		0x2e,
		0xe,
		0x2e,
		0x2c4,
		0xb,
		0x2e,
		0x3,
		0x2e,
		0x3,
		0x2e,
		0x3,
		0x2e,
		0x3,
		0x2e,
		0x3,
		0x2e,
		0x3,
		0x2e,
		0x3,
		0x2e,
		0x7,
		0x2e,
		0x2cd,
		0xa,
		0x2e,
		0xc,
		0x2e,
		0xe,
		0x2e,
		0x2d0,
		0xb,
		0x2e,
		0x3,
		0x2e,
		0x3,
		0x2e,
		0x3,
		0x2e,
		0x3,
		0x2e,
		0x3,
		0x2e,
		0x3,
		0x2e,
		0x3,
		0x2e,
		0x7,
		0x2e,
		0x2d9,
		0xa,
		0x2e,
		0xc,
		0x2e,
		0xe,
		0x2e,
		0x2dc,
		0xb,
		0x2e,
		0x3,
		0x2e,
		0x3,
		0x2e,
		0x3,
		0x2e,
		0x5,
		0x2e,
		0x2e1,
		0xa,
		0x2e,
		0x3,
		0x2f,
		0x3,
		0x2f,
		0x3,
		0x2f,
		0x7,
		0x2f,
		0x2e6,
		0xa,
		0x2f,
		0xc,
		0x2f,
		0xe,
		0x2f,
		0x2e9,
		0xb,
		0x2f,
		0x3,
		0x2f,
		0x3,
		0x2f,
		0x3,
		0x2f,
		0x5,
		0x2f,
		0x2ee,
		0xa,
		0x2f,
		0x3,
		0x30,
		0x3,
		0x30,
		0x3,
		0x30,
		0x3,
		0x31,
		0x3,
		0x31,
		0x3,
		0x31,
		0x3,
		0x31,
		0x3,
		0x31,
		0x3,
		0x31,
		0x3,
		0x31,
		0x3,
		0x31,
		0x3,
		0x31,
		0x3,
		0x31,
		0x5,
		0x31,
		0x2fd,
		0xa,
		0x31,
		0x3,
		0x32,
		0x3,
		0x32,
		0x3,
		0x32,
		0x3,
		0x32,
		0x3,
		0x32,
		0x3,
		0x32,
		0x3,
		0x32,
		0x3,
		0x32,
		0x3,
		0x32,
		0x3,
		0x32,
		0x3,
		0x32,
		0x7,
		0x32,
		0x30a,
		0xa,
		0x32,
		0xc,
		0x32,
		0xe,
		0x32,
		0x30d,
		0xb,
		0x32,
		0x3,
		0x32,
		0x3,
		0x32,
		0x3,
		0x32,
		0x3,
		0x33,
		0x3,
		0x33,
		0x3,
		0x33,
		0x3,
		0x33,
		0x3,
		0x33,
		0x3,
		0x33,
		0x3,
		0x33,
		0x3,
		0x33,
		0x3,
		0x33,
		0x3,
		0x33,
		0x5,
		0x33,
		0x31c,
		0xa,
		0x33,
		0x3,
		0x34,
		0x3,
		0x34,
		0x3,
		0x34,
		0x7,
		0x34,
		0x321,
		0xa,
		0x34,
		0xc,
		0x34,
		0xe,
		0x34,
		0x324,
		0xb,
		0x34,
		0x3,
		0x34,
		0x3,
		0x34,
		0x3,
		0x34,
		0x3,
		0x35,
		0x3,
		0x35,
		0x3,
		0x35,
		0x3,
		0x35,
		0x3,
		0x35,
		0x3,
		0x35,
		0x3,
		0x36,
		0x3,
		0x36,
		0x3,
		0x36,
		0x3,
		0x36,
		0x5,
		0x36,
		0x333,
		0xa,
		0x36,
		0x3,
		0x37,
		0x3,
		0x37,
		0x3,
		0x37,
		0x3,
		0x37,
		0x3,
		0x37,
		0x3,
		0x37,
		0x3,
		0x37,
		0x3,
		0x37,
		0x5,
		0x37,
		0x33d,
		0xa,
		0x37,
		0x3,
		0x38,
		0x3,
		0x38,
		0x3,
		0x38,
		0x3,
		0x38,
		0x3,
		0x38,
		0x3,
		0x38,
		0x3,
		0x39,
		0x3,
		0x39,
		0x3,
		0x39,
		0x3,
		0x39,
		0x3,
		0x39,
		0x3,
		0x39,
		0x3,
		0x39,
		0x3,
		0x39,
		0x3,
		0x39,
		0x3,
		0x39,
		0x6,
		0x39,
		0x34f,
		0xa,
		0x39,
		0xd,
		0x39,
		0xe,
		0x39,
		0x350,
		0x3,
		0x3a,
		0x3,
		0x3a,
		0x3,
		0x3a,
		0x3,
		0x3a,
		0x3,
		0x3a,
		0x3,
		0x3a,
		0x3,
		0x3a,
		0x3,
		0x3a,
		0x3,
		0x3a,
		0x3,
		0x3a,
		0x6,
		0x3a,
		0x35d,
		0xa,
		0x3a,
		0xd,
		0x3a,
		0xe,
		0x3a,
		0x35e,
		0x3,
		0x3b,
		0x3,
		0x3b,
		0x3,
		0x3b,
		0x3,
		0x3b,
		0x3,
		0x3b,
		0x3,
		0x3c,
		0x3,
		0x3c,
		0x3,
		0x3c,
		0x7,
		0x3c,
		0x369,
		0xa,
		0x3c,
		0xc,
		0x3c,
		0xe,
		0x3c,
		0x36c,
		0xb,
		0x3c,
		0x3,
		0x3c,
		0x3,
		0x3c,
		0x3,
		0x3d,
		0x3,
		0x3d,
		0x3,
		0x3d,
		0x3,
		0x3d,
		0x3,
		0x3d,
		0x3,
		0x3d,
		0x3,
		0x3d,
		0x3,
		0x3e,
		0x3,
		0x3e,
		0x3,
		0x3e,
		0x3,
		0x3e,
		0x3,
		0x3e,
		0x3,
		0x3e,
		0x3,
		0x3f,
		0x3,
		0x3f,
		0x3,
		0x3f,
		0x3,
		0x3f,
		0x3,
		0x3f,
		0x3,
		0x3f,
		0x3,
		0x3f,
		0x3,
		0x3f,
		0x3,
		0x3f,
		0x7,
		0x3f,
		0x386,
		0xa,
		0x3f,
		0xc,
		0x3f,
		0xe,
		0x3f,
		0x389,
		0xb,
		0x3f,
		0x3,
		0x40,
		0x3,
		0x40,
		0x3,
		0x40,
		0x3,
		0x40,
		0x3,
		0x40,
		0x3,
		0x40,
		0x3,
		0x40,
		0x3,
		0x40,
		0x3,
		0x40,
		0x3,
		0x40,
		0x7,
		0x40,
		0x395,
		0xa,
		0x40,
		0xc,
		0x40,
		0xe,
		0x40,
		0x398,
		0xb,
		0x40,
		0x3,
		0x41,
		0x3,
		0x41,
		0x3,
		0x41,
		0x3,
		0x41,
		0x3,
		0x41,
		0x3,
		0x41,
		0x3,
		0x41,
		0x3,
		0x41,
		0x3,
		0x41,
		0x3,
		0x41,
		0x3,
		0x41,
		0x3,
		0x41,
		0x3,
		0x41,
		0x3,
		0x41,
		0x3,
		0x41,
		0x3,
		0x41,
		0x3,
		0x41,
		0x3,
		0x41,
		0x5,
		0x41,
		0x3ac,
		0xa,
		0x41,
		0x3,
		0x42,
		0x3,
		0x42,
		0x3,
		0x42,
		0x3,
		0x42,
		0x3,
		0x42,
		0x5,
		0x42,
		0x3b3,
		0xa,
		0x42,
		0x3,
		0x42,
		0x3,
		0x42,
		0x3,
		0x42,
		0x5,
		0x42,
		0x3b8,
		0xa,
		0x42,
		0x7,
		0x42,
		0x3ba,
		0xa,
		0x42,
		0xc,
		0x42,
		0xe,
		0x42,
		0x3bd,
		0xb,
		0x42,
		0x3,
		0x42,
		0x3,
		0x42,
		0x3,
		0x42,
		0x3,
		0x43,
		0x3,
		0x43,
		0x3,
		0x43,
		0x3,
		0x43,
		0x3,
		0x43,
		0x3,
		0x43,
		0x3,
		0x43,
		0x3,
		0x43,
		0x3,
		0x43,
		0x3,
		0x43,
		0x5,
		0x43,
		0x3cc,
		0xa,
		0x43,
		0x3,
		0x44,
		0x3,
		0x44,
		0x3,
		0x44,
		0x3,
		0x44,
		0x3,
		0x44,
		0x3,
		0x44,
		0x3,
		0x44,
		0x3,
		0x44,
		0x3,
		0x44,
		0x3,
		0x44,
		0x3,
		0x44,
		0x3,
		0x44,
		0x3,
		0x45,
		0x3,
		0x45,
		0x3,
		0x45,
		0x3,
		0x45,
		0x5,
		0x45,
		0x3de,
		0xa,
		0x45,
		0x3,
		0x45,
		0x3,
		0x45,
		0x3,
		0x45,
		0x7,
		0x45,
		0x3e3,
		0xa,
		0x45,
		0xc,
		0x45,
		0xe,
		0x45,
		0x3e6,
		0xb,
		0x45,
		0x3,
		0x46,
		0x3,
		0x46,
		0x3,
		0x46,
		0x3,
		0x46,
		0x3,
		0x46,
		0x3,
		0x46,
		0x3,
		0x46,
		0x7,
		0x46,
		0x3ef,
		0xa,
		0x46,
		0xc,
		0x46,
		0xe,
		0x46,
		0x3f2,
		0xb,
		0x46,
		0x3,
		0x47,
		0x3,
		0x47,
		0x3,
		0x47,
		0x3,
		0x47,
		0x3,
		0x47,
		0x5,
		0x47,
		0x3f9,
		0xa,
		0x47,
		0x3,
		0x47,
		0x3,
		0x47,
		0x3,
		0x47,
		0x3,
		0x48,
		0x3,
		0x48,
		0x3,
		0x48,
		0x3,
		0x48,
		0x3,
		0x48,
		0x3,
		0x48,
		0x3,
		0x48,
		0x5,
		0x48,
		0x405,
		0xa,
		0x48,
		0x3,
		0x48,
		0x3,
		0x48,
		0x3,
		0x48,
		0x3,
		0x49,
		0x3,
		0x49,
		0x3,
		0x49,
		0x3,
		0x49,
		0x3,
		0x49,
		0x3,
		0x49,
		0x3,
		0x49,
		0x7,
		0x49,
		0x411,
		0xa,
		0x49,
		0xc,
		0x49,
		0xe,
		0x49,
		0x414,
		0xb,
		0x49,
		0x3,
		0x49,
		0x3,
		0x49,
		0x3,
		0x49,
		0x3,
		0x4a,
		0x3,
		0x4a,
		0x3,
		0x4a,
		0x3,
		0x4a,
		0x3,
		0x4a,
		0x3,
		0x4a,
		0x7,
		0x4a,
		0x41f,
		0xa,
		0x4a,
		0xc,
		0x4a,
		0xe,
		0x4a,
		0x422,
		0xb,
		0x4a,
		0x3,
		0x4b,
		0x3,
		0x4b,
		0x3,
		0x4b,
		0x3,
		0x4b,
		0x3,
		0x4b,
		0x7,
		0x4b,
		0x429,
		0xa,
		0x4b,
		0xc,
		0x4b,
		0xe,
		0x4b,
		0x42c,
		0xb,
		0x4b,
		0x5,
		0x4b,
		0x42e,
		0xa,
		0x4b,
		0x3,
		0x4c,
		0x3,
		0x4c,
		0x3,
		0x4c,
		0x3,
		0x4c,
		0x3,
		0x4c,
		0x5,
		0x4c,
		0x435,
		0xa,
		0x4c,
		0x3,
		0x4c,
		0x3,
		0x4c,
		0x3,
		0x4c,
		0x3,
		0x4c,
		0x5,
		0x4c,
		0x43b,
		0xa,
		0x4c,
		0x7,
		0x4c,
		0x43d,
		0xa,
		0x4c,
		0xc,
		0x4c,
		0xe,
		0x4c,
		0x440,
		0xb,
		0x4c,
		0x3,
		0x4c,
		0x3,
		0x4c,
		0x3,
		0x4c,
		0x3,
		0x4d,
		0x3,
		0x4d,
		0x3,
		0x4e,
		0x3,
		0x4e,
		0x3,
		0x4e,
		0x3,
		0x4e,
		0x3,
		0x4e,
		0x3,
		0x4e,
		0x3,
		0x4e,
		0x3,
		0x4e,
		0x7,
		0x4e,
		0x44f,
		0xa,
		0x4e,
		0xc,
		0x4e,
		0xe,
		0x4e,
		0x452,
		0xb,
		0x4e,
		0x3,
		0x4f,
		0x3,
		0x4f,
		0x3,
		0x50,
		0x7,
		0x50,
		0x457,
		0xa,
		0x50,
		0xc,
		0x50,
		0xe,
		0x50,
		0x45a,
		0xb,
		0x50,
		0x3,
		0x50,
		0x2,
		0x2,
		0x51,
		0x2,
		0x4,
		0x6,
		0x8,
		0xa,
		0xc,
		0xe,
		0x10,
		0x12,
		0x14,
		0x16,
		0x18,
		0x1a,
		0x1c,
		0x1e,
		0x20,
		0x22,
		0x24,
		0x26,
		0x28,
		0x2a,
		0x2c,
		0x2e,
		0x30,
		0x32,
		0x34,
		0x36,
		0x38,
		0x3a,
		0x3c,
		0x3e,
		0x40,
		0x42,
		0x44,
		0x46,
		0x48,
		0x4a,
		0x4c,
		0x4e,
		0x50,
		0x52,
		0x54,
		0x56,
		0x58,
		0x5a,
		0x5c,
		0x5e,
		0x60,
		0x62,
		0x64,
		0x66,
		0x68,
		0x6a,
		0x6c,
		0x6e,
		0x70,
		0x72,
		0x74,
		0x76,
		0x78,
		0x7a,
		0x7c,
		0x7e,
		0x80,
		0x82,
		0x84,
		0x86,
		0x88,
		0x8a,
		0x8c,
		0x8e,
		0x90,
		0x92,
		0x94,
		0x96,
		0x98,
		0x9a,
		0x9c,
		0x9e,
		0x2,
		0xb,
		0x3,
		0x2,
		0x12,
		0x15,
		0x4,
		0x2,
		0x20,
		0x20,
		0x2e,
		0x2e,
		0x3,
		0x2,
		0x22,
		0x23,
		0x5,
		0x2,
		0xd,
		0xd,
		0x16,
		0x17,
		0x2f,
		0x31,
		0x3,
		0x2,
		0x27,
		0x28,
		0x4,
		0x2,
		0x4,
		0x4,
		0x40,
		0x40,
		0x4,
		0x2,
		0x1f,
		0x1f,
		0x36,
		0x37,
		0x6,
		0x2,
		0x22,
		0x24,
		0x34,
		0x34,
		0x36,
		0x37,
		0x3f,
		0x3f,
		0x3,
		0x2,
		0x12,
		0x13,
		0x2,
		0x4bc,
		0x2,
		0xa0,
		0x3,
		0x2,
		0x2,
		0x2,
		0x4,
		0xdf,
		0x3,
		0x2,
		0x2,
		0x2,
		0x6,
		0xfb,
		0x3,
		0x2,
		0x2,
		0x2,
		0x8,
		0x113,
		0x3,
		0x2,
		0x2,
		0x2,
		0xa,
		0x115,
		0x3,
		0x2,
		0x2,
		0x2,
		0xc,
		0x117,
		0x3,
		0x2,
		0x2,
		0x2,
		0xe,
		0x127,
		0x3,
		0x2,
		0x2,
		0x2,
		0x10,
		0x144,
		0x3,
		0x2,
		0x2,
		0x2,
		0x12,
		0x146,
		0x3,
		0x2,
		0x2,
		0x2,
		0x14,
		0x148,
		0x3,
		0x2,
		0x2,
		0x2,
		0x16,
		0x154,
		0x3,
		0x2,
		0x2,
		0x2,
		0x18,
		0x157,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1a,
		0x16e,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1c,
		0x172,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1e,
		0x17c,
		0x3,
		0x2,
		0x2,
		0x2,
		0x20,
		0x18f,
		0x3,
		0x2,
		0x2,
		0x2,
		0x22,
		0x1a8,
		0x3,
		0x2,
		0x2,
		0x2,
		0x24,
		0x1ab,
		0x3,
		0x2,
		0x2,
		0x2,
		0x26,
		0x1b1,
		0x3,
		0x2,
		0x2,
		0x2,
		0x28,
		0x1b5,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2a,
		0x1b8,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2c,
		0x1bc,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2e,
		0x1bf,
		0x3,
		0x2,
		0x2,
		0x2,
		0x30,
		0x1d2,
		0x3,
		0x2,
		0x2,
		0x2,
		0x32,
		0x1da,
		0x3,
		0x2,
		0x2,
		0x2,
		0x34,
		0x1e9,
		0x3,
		0x2,
		0x2,
		0x2,
		0x36,
		0x1ed,
		0x3,
		0x2,
		0x2,
		0x2,
		0x38,
		0x1f9,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3a,
		0x203,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3c,
		0x20e,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3e,
		0x227,
		0x3,
		0x2,
		0x2,
		0x2,
		0x40,
		0x22d,
		0x3,
		0x2,
		0x2,
		0x2,
		0x42,
		0x248,
		0x3,
		0x2,
		0x2,
		0x2,
		0x44,
		0x24a,
		0x3,
		0x2,
		0x2,
		0x2,
		0x46,
		0x252,
		0x3,
		0x2,
		0x2,
		0x2,
		0x48,
		0x256,
		0x3,
		0x2,
		0x2,
		0x2,
		0x4a,
		0x27a,
		0x3,
		0x2,
		0x2,
		0x2,
		0x4c,
		0x27c,
		0x3,
		0x2,
		0x2,
		0x2,
		0x4e,
		0x282,
		0x3,
		0x2,
		0x2,
		0x2,
		0x50,
		0x288,
		0x3,
		0x2,
		0x2,
		0x2,
		0x52,
		0x28c,
		0x3,
		0x2,
		0x2,
		0x2,
		0x54,
		0x291,
		0x3,
		0x2,
		0x2,
		0x2,
		0x56,
		0x296,
		0x3,
		0x2,
		0x2,
		0x2,
		0x58,
		0x29b,
		0x3,
		0x2,
		0x2,
		0x2,
		0x5a,
		0x2e0,
		0x3,
		0x2,
		0x2,
		0x2,
		0x5c,
		0x2e2,
		0x3,
		0x2,
		0x2,
		0x2,
		0x5e,
		0x2ef,
		0x3,
		0x2,
		0x2,
		0x2,
		0x60,
		0x2fc,
		0x3,
		0x2,
		0x2,
		0x2,
		0x62,
		0x2fe,
		0x3,
		0x2,
		0x2,
		0x2,
		0x64,
		0x31b,
		0x3,
		0x2,
		0x2,
		0x2,
		0x66,
		0x31d,
		0x3,
		0x2,
		0x2,
		0x2,
		0x68,
		0x328,
		0x3,
		0x2,
		0x2,
		0x2,
		0x6a,
		0x332,
		0x3,
		0x2,
		0x2,
		0x2,
		0x6c,
		0x33c,
		0x3,
		0x2,
		0x2,
		0x2,
		0x6e,
		0x33e,
		0x3,
		0x2,
		0x2,
		0x2,
		0x70,
		0x344,
		0x3,
		0x2,
		0x2,
		0x2,
		0x72,
		0x352,
		0x3,
		0x2,
		0x2,
		0x2,
		0x74,
		0x360,
		0x3,
		0x2,
		0x2,
		0x2,
		0x76,
		0x365,
		0x3,
		0x2,
		0x2,
		0x2,
		0x78,
		0x36f,
		0x3,
		0x2,
		0x2,
		0x2,
		0x7a,
		0x376,
		0x3,
		0x2,
		0x2,
		0x2,
		0x7c,
		0x37c,
		0x3,
		0x2,
		0x2,
		0x2,
		0x7e,
		0x38a,
		0x3,
		0x2,
		0x2,
		0x2,
		0x80,
		0x3ab,
		0x3,
		0x2,
		0x2,
		0x2,
		0x82,
		0x3ad,
		0x3,
		0x2,
		0x2,
		0x2,
		0x84,
		0x3cb,
		0x3,
		0x2,
		0x2,
		0x2,
		0x86,
		0x3cd,
		0x3,
		0x2,
		0x2,
		0x2,
		0x88,
		0x3e4,
		0x3,
		0x2,
		0x2,
		0x2,
		0x8a,
		0x3e7,
		0x3,
		0x2,
		0x2,
		0x2,
		0x8c,
		0x3f3,
		0x3,
		0x2,
		0x2,
		0x2,
		0x8e,
		0x3fd,
		0x3,
		0x2,
		0x2,
		0x2,
		0x90,
		0x409,
		0x3,
		0x2,
		0x2,
		0x2,
		0x92,
		0x418,
		0x3,
		0x2,
		0x2,
		0x2,
		0x94,
		0x42d,
		0x3,
		0x2,
		0x2,
		0x2,
		0x96,
		0x42f,
		0x3,
		0x2,
		0x2,
		0x2,
		0x98,
		0x444,
		0x3,
		0x2,
		0x2,
		0x2,
		0x9a,
		0x446,
		0x3,
		0x2,
		0x2,
		0x2,
		0x9c,
		0x453,
		0x3,
		0x2,
		0x2,
		0x2,
		0x9e,
		0x458,
		0x3,
		0x2,
		0x2,
		0x2,
		0xa0,
		0xaa,
		0x5,
		0x9e,
		0x50,
		0x2,
		0xa1,
		0xa5,
		0x5,
		0x4,
		0x3,
		0x2,
		0xa2,
		0xa4,
		0x9,
		0x2,
		0x2,
		0x2,
		0xa3,
		0xa2,
		0x3,
		0x2,
		0x2,
		0x2,
		0xa4,
		0xa7,
		0x3,
		0x2,
		0x2,
		0x2,
		0xa5,
		0xa3,
		0x3,
		0x2,
		0x2,
		0x2,
		0xa5,
		0xa6,
		0x3,
		0x2,
		0x2,
		0x2,
		0xa6,
		0xa9,
		0x3,
		0x2,
		0x2,
		0x2,
		0xa7,
		0xa5,
		0x3,
		0x2,
		0x2,
		0x2,
		0xa8,
		0xa1,
		0x3,
		0x2,
		0x2,
		0x2,
		0xa9,
		0xac,
		0x3,
		0x2,
		0x2,
		0x2,
		0xaa,
		0xa8,
		0x3,
		0x2,
		0x2,
		0x2,
		0xaa,
		0xab,
		0x3,
		0x2,
		0x2,
		0x2,
		0xab,
		0xb6,
		0x3,
		0x2,
		0x2,
		0x2,
		0xac,
		0xaa,
		0x3,
		0x2,
		0x2,
		0x2,
		0xad,
		0xb1,
		0x5,
		0x6,
		0x4,
		0x2,
		0xae,
		0xb0,
		0x9,
		0x2,
		0x2,
		0x2,
		0xaf,
		0xae,
		0x3,
		0x2,
		0x2,
		0x2,
		0xb0,
		0xb3,
		0x3,
		0x2,
		0x2,
		0x2,
		0xb1,
		0xaf,
		0x3,
		0x2,
		0x2,
		0x2,
		0xb1,
		0xb2,
		0x3,
		0x2,
		0x2,
		0x2,
		0xb2,
		0xb5,
		0x3,
		0x2,
		0x2,
		0x2,
		0xb3,
		0xb1,
		0x3,
		0x2,
		0x2,
		0x2,
		0xb4,
		0xad,
		0x3,
		0x2,
		0x2,
		0x2,
		0xb5,
		0xb8,
		0x3,
		0x2,
		0x2,
		0x2,
		0xb6,
		0xb4,
		0x3,
		0x2,
		0x2,
		0x2,
		0xb6,
		0xb7,
		0x3,
		0x2,
		0x2,
		0x2,
		0xb7,
		0xc2,
		0x3,
		0x2,
		0x2,
		0x2,
		0xb8,
		0xb6,
		0x3,
		0x2,
		0x2,
		0x2,
		0xb9,
		0xbd,
		0x5,
		0x8,
		0x5,
		0x2,
		0xba,
		0xbc,
		0x9,
		0x2,
		0x2,
		0x2,
		0xbb,
		0xba,
		0x3,
		0x2,
		0x2,
		0x2,
		0xbc,
		0xbf,
		0x3,
		0x2,
		0x2,
		0x2,
		0xbd,
		0xbb,
		0x3,
		0x2,
		0x2,
		0x2,
		0xbd,
		0xbe,
		0x3,
		0x2,
		0x2,
		0x2,
		0xbe,
		0xc1,
		0x3,
		0x2,
		0x2,
		0x2,
		0xbf,
		0xbd,
		0x3,
		0x2,
		0x2,
		0x2,
		0xc0,
		0xb9,
		0x3,
		0x2,
		0x2,
		0x2,
		0xc1,
		0xc4,
		0x3,
		0x2,
		0x2,
		0x2,
		0xc2,
		0xc0,
		0x3,
		0x2,
		0x2,
		0x2,
		0xc2,
		0xc3,
		0x3,
		0x2,
		0x2,
		0x2,
		0xc3,
		0xce,
		0x3,
		0x2,
		0x2,
		0x2,
		0xc4,
		0xc2,
		0x3,
		0x2,
		0x2,
		0x2,
		0xc5,
		0xc9,
		0x5,
		0x64,
		0x33,
		0x2,
		0xc6,
		0xc8,
		0x9,
		0x2,
		0x2,
		0x2,
		0xc7,
		0xc6,
		0x3,
		0x2,
		0x2,
		0x2,
		0xc8,
		0xcb,
		0x3,
		0x2,
		0x2,
		0x2,
		0xc9,
		0xc7,
		0x3,
		0x2,
		0x2,
		0x2,
		0xc9,
		0xca,
		0x3,
		0x2,
		0x2,
		0x2,
		0xca,
		0xcd,
		0x3,
		0x2,
		0x2,
		0x2,
		0xcb,
		0xc9,
		0x3,
		0x2,
		0x2,
		0x2,
		0xcc,
		0xc5,
		0x3,
		0x2,
		0x2,
		0x2,
		0xcd,
		0xd0,
		0x3,
		0x2,
		0x2,
		0x2,
		0xce,
		0xcc,
		0x3,
		0x2,
		0x2,
		0x2,
		0xce,
		0xcf,
		0x3,
		0x2,
		0x2,
		0x2,
		0xcf,
		0xd1,
		0x3,
		0x2,
		0x2,
		0x2,
		0xd0,
		0xce,
		0x3,
		0x2,
		0x2,
		0x2,
		0xd1,
		0xd2,
		0x7,
		0x2,
		0x2,
		0x3,
		0xd2,
		0x3,
		0x3,
		0x2,
		0x2,
		0x2,
		0xd3,
		0xd4,
		0x7,
		0x1d,
		0x2,
		0x2,
		0xd4,
		0xd5,
		0x5,
		0x9e,
		0x50,
		0x2,
		0xd5,
		0xd6,
		0x7,
		0x2e,
		0x2,
		0x2,
		0xd6,
		0xd7,
		0x5,
		0x9e,
		0x50,
		0x2,
		0xd7,
		0xd8,
		0x7,
		0x3,
		0x2,
		0x2,
		0xd8,
		0xd9,
		0x5,
		0x9e,
		0x50,
		0x2,
		0xd9,
		0xe0,
		0x3,
		0x2,
		0x2,
		0x2,
		0xda,
		0xdb,
		0x7,
		0x1d,
		0x2,
		0x2,
		0xdb,
		0xdc,
		0x5,
		0x9e,
		0x50,
		0x2,
		0xdc,
		0xdd,
		0x7,
		0x2e,
		0x2,
		0x2,
		0xdd,
		0xde,
		0x5,
		0x9e,
		0x50,
		0x2,
		0xde,
		0xe0,
		0x3,
		0x2,
		0x2,
		0x2,
		0xdf,
		0xd3,
		0x3,
		0x2,
		0x2,
		0x2,
		0xdf,
		0xda,
		0x3,
		0x2,
		0x2,
		0x2,
		0xe0,
		0x5,
		0x3,
		0x2,
		0x2,
		0x2,
		0xe1,
		0xe2,
		0x7,
		0x19,
		0x2,
		0x2,
		0xe2,
		0xe3,
		0x5,
		0x9e,
		0x50,
		0x2,
		0xe3,
		0xe4,
		0x9,
		0x3,
		0x2,
		0x2,
		0xe4,
		0xe5,
		0x5,
		0x9e,
		0x50,
		0x2,
		0xe5,
		0xe6,
		0x5,
		0xe,
		0x8,
		0x2,
		0xe6,
		0xe7,
		0x7,
		0x3,
		0x2,
		0x2,
		0xe7,
		0xe8,
		0x5,
		0x9e,
		0x50,
		0x2,
		0xe8,
		0xfc,
		0x3,
		0x2,
		0x2,
		0x2,
		0xe9,
		0xea,
		0x7,
		0x19,
		0x2,
		0x2,
		0xea,
		0xeb,
		0x5,
		0x9e,
		0x50,
		0x2,
		0xeb,
		0xec,
		0x9,
		0x3,
		0x2,
		0x2,
		0xec,
		0xed,
		0x5,
		0x9e,
		0x50,
		0x2,
		0xed,
		0xee,
		0x7,
		0x3,
		0x2,
		0x2,
		0xee,
		0xef,
		0x5,
		0x9e,
		0x50,
		0x2,
		0xef,
		0xfc,
		0x3,
		0x2,
		0x2,
		0x2,
		0xf0,
		0xf1,
		0x7,
		0x19,
		0x2,
		0x2,
		0xf1,
		0xf2,
		0x5,
		0x9e,
		0x50,
		0x2,
		0xf2,
		0xf3,
		0x9,
		0x3,
		0x2,
		0x2,
		0xf3,
		0xf4,
		0x5,
		0x9e,
		0x50,
		0x2,
		0xf4,
		0xf5,
		0x5,
		0xe,
		0x8,
		0x2,
		0xf5,
		0xfc,
		0x3,
		0x2,
		0x2,
		0x2,
		0xf6,
		0xf7,
		0x7,
		0x19,
		0x2,
		0x2,
		0xf7,
		0xf8,
		0x5,
		0x9e,
		0x50,
		0x2,
		0xf8,
		0xf9,
		0x9,
		0x3,
		0x2,
		0x2,
		0xf9,
		0xfa,
		0x5,
		0x9e,
		0x50,
		0x2,
		0xfa,
		0xfc,
		0x3,
		0x2,
		0x2,
		0x2,
		0xfb,
		0xe1,
		0x3,
		0x2,
		0x2,
		0x2,
		0xfb,
		0xe9,
		0x3,
		0x2,
		0x2,
		0x2,
		0xfb,
		0xf0,
		0x3,
		0x2,
		0x2,
		0x2,
		0xfb,
		0xf6,
		0x3,
		0x2,
		0x2,
		0x2,
		0xfc,
		0x7,
		0x3,
		0x2,
		0x2,
		0x2,
		0xfd,
		0xfe,
		0x7,
		0x1c,
		0x2,
		0x2,
		0xfe,
		0x102,
		0x5,
		0x9e,
		0x50,
		0x2,
		0xff,
		0x100,
		0x5,
		0xa,
		0x6,
		0x2,
		0x100,
		0x101,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x101,
		0x103,
		0x3,
		0x2,
		0x2,
		0x2,
		0x102,
		0xff,
		0x3,
		0x2,
		0x2,
		0x2,
		0x102,
		0x103,
		0x3,
		0x2,
		0x2,
		0x2,
		0x103,
		0x104,
		0x3,
		0x2,
		0x2,
		0x2,
		0x104,
		0x105,
		0x9,
		0x3,
		0x2,
		0x2,
		0x105,
		0x106,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x106,
		0x107,
		0x7,
		0x3,
		0x2,
		0x2,
		0x107,
		0x108,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x108,
		0x114,
		0x3,
		0x2,
		0x2,
		0x2,
		0x109,
		0x10a,
		0x7,
		0x1c,
		0x2,
		0x2,
		0x10a,
		0x10e,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x10b,
		0x10c,
		0x5,
		0xa,
		0x6,
		0x2,
		0x10c,
		0x10d,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x10d,
		0x10f,
		0x3,
		0x2,
		0x2,
		0x2,
		0x10e,
		0x10b,
		0x3,
		0x2,
		0x2,
		0x2,
		0x10e,
		0x10f,
		0x3,
		0x2,
		0x2,
		0x2,
		0x10f,
		0x110,
		0x3,
		0x2,
		0x2,
		0x2,
		0x110,
		0x111,
		0x9,
		0x3,
		0x2,
		0x2,
		0x111,
		0x112,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x112,
		0x114,
		0x3,
		0x2,
		0x2,
		0x2,
		0x113,
		0xfd,
		0x3,
		0x2,
		0x2,
		0x2,
		0x113,
		0x109,
		0x3,
		0x2,
		0x2,
		0x2,
		0x114,
		0x9,
		0x3,
		0x2,
		0x2,
		0x2,
		0x115,
		0x116,
		0x5,
		0x9c,
		0x4f,
		0x2,
		0x116,
		0xb,
		0x3,
		0x2,
		0x2,
		0x2,
		0x117,
		0x118,
		0x7,
		0x1b,
		0x2,
		0x2,
		0x118,
		0x119,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x119,
		0x11a,
		0x5,
		0xe,
		0x8,
		0x2,
		0x11a,
		0x11b,
		0x5,
		0x66,
		0x34,
		0x2,
		0x11b,
		0x11c,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x11c,
		0xd,
		0x3,
		0x2,
		0x2,
		0x2,
		0x11d,
		0x124,
		0x5,
		0x10,
		0x9,
		0x2,
		0x11e,
		0x11f,
		0x7,
		0x2a,
		0x2,
		0x2,
		0x11f,
		0x120,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x120,
		0x121,
		0x5,
		0x10,
		0x9,
		0x2,
		0x121,
		0x123,
		0x3,
		0x2,
		0x2,
		0x2,
		0x122,
		0x11e,
		0x3,
		0x2,
		0x2,
		0x2,
		0x123,
		0x126,
		0x3,
		0x2,
		0x2,
		0x2,
		0x124,
		0x122,
		0x3,
		0x2,
		0x2,
		0x2,
		0x124,
		0x125,
		0x3,
		0x2,
		0x2,
		0x2,
		0x125,
		0x128,
		0x3,
		0x2,
		0x2,
		0x2,
		0x126,
		0x124,
		0x3,
		0x2,
		0x2,
		0x2,
		0x127,
		0x11d,
		0x3,
		0x2,
		0x2,
		0x2,
		0x127,
		0x128,
		0x3,
		0x2,
		0x2,
		0x2,
		0x128,
		0x129,
		0x3,
		0x2,
		0x2,
		0x2,
		0x129,
		0x12a,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x12a,
		0xf,
		0x3,
		0x2,
		0x2,
		0x2,
		0x12b,
		0x12d,
		0x9,
		0x4,
		0x2,
		0x2,
		0x12c,
		0x12b,
		0x3,
		0x2,
		0x2,
		0x2,
		0x12c,
		0x12d,
		0x3,
		0x2,
		0x2,
		0x2,
		0x12d,
		0x12e,
		0x3,
		0x2,
		0x2,
		0x2,
		0x12e,
		0x12f,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x12f,
		0x130,
		0x5,
		0x12,
		0xa,
		0x2,
		0x130,
		0x137,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x131,
		0x132,
		0x7,
		0x24,
		0x2,
		0x2,
		0x132,
		0x133,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x133,
		0x134,
		0x5,
		0x14,
		0xb,
		0x2,
		0x134,
		0x136,
		0x3,
		0x2,
		0x2,
		0x2,
		0x135,
		0x131,
		0x3,
		0x2,
		0x2,
		0x2,
		0x136,
		0x139,
		0x3,
		0x2,
		0x2,
		0x2,
		0x137,
		0x135,
		0x3,
		0x2,
		0x2,
		0x2,
		0x137,
		0x138,
		0x3,
		0x2,
		0x2,
		0x2,
		0x138,
		0x145,
		0x3,
		0x2,
		0x2,
		0x2,
		0x139,
		0x137,
		0x3,
		0x2,
		0x2,
		0x2,
		0x13a,
		0x141,
		0x5,
		0x14,
		0xb,
		0x2,
		0x13b,
		0x13c,
		0x7,
		0x24,
		0x2,
		0x2,
		0x13c,
		0x13d,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x13d,
		0x13e,
		0x5,
		0x14,
		0xb,
		0x2,
		0x13e,
		0x140,
		0x3,
		0x2,
		0x2,
		0x2,
		0x13f,
		0x13b,
		0x3,
		0x2,
		0x2,
		0x2,
		0x140,
		0x143,
		0x3,
		0x2,
		0x2,
		0x2,
		0x141,
		0x13f,
		0x3,
		0x2,
		0x2,
		0x2,
		0x141,
		0x142,
		0x3,
		0x2,
		0x2,
		0x2,
		0x142,
		0x145,
		0x3,
		0x2,
		0x2,
		0x2,
		0x143,
		0x141,
		0x3,
		0x2,
		0x2,
		0x2,
		0x144,
		0x12c,
		0x3,
		0x2,
		0x2,
		0x2,
		0x144,
		0x13a,
		0x3,
		0x2,
		0x2,
		0x2,
		0x145,
		0x11,
		0x3,
		0x2,
		0x2,
		0x2,
		0x146,
		0x147,
		0x5,
		0x9c,
		0x4f,
		0x2,
		0x147,
		0x13,
		0x3,
		0x2,
		0x2,
		0x2,
		0x148,
		0x149,
		0x7,
		0x4,
		0x2,
		0x2,
		0x149,
		0x14a,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x14a,
		0x14f,
		0x5,
		0x16,
		0xc,
		0x2,
		0x14b,
		0x14c,
		0x7,
		0x5,
		0x2,
		0x2,
		0x14c,
		0x14d,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x14d,
		0x14e,
		0x5,
		0x48,
		0x25,
		0x2,
		0x14e,
		0x150,
		0x3,
		0x2,
		0x2,
		0x2,
		0x14f,
		0x14b,
		0x3,
		0x2,
		0x2,
		0x2,
		0x14f,
		0x150,
		0x3,
		0x2,
		0x2,
		0x2,
		0x150,
		0x151,
		0x3,
		0x2,
		0x2,
		0x2,
		0x151,
		0x152,
		0x7,
		0x6,
		0x2,
		0x2,
		0x152,
		0x153,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x153,
		0x15,
		0x3,
		0x2,
		0x2,
		0x2,
		0x154,
		0x155,
		0x5,
		0x9c,
		0x4f,
		0x2,
		0x155,
		0x156,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x156,
		0x17,
		0x3,
		0x2,
		0x2,
		0x2,
		0x157,
		0x158,
		0x7,
		0x1a,
		0x2,
		0x2,
		0x158,
		0x15a,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x159,
		0x15b,
		0x5,
		0x1a,
		0xe,
		0x2,
		0x15a,
		0x159,
		0x3,
		0x2,
		0x2,
		0x2,
		0x15a,
		0x15b,
		0x3,
		0x2,
		0x2,
		0x2,
		0x15b,
		0x15c,
		0x3,
		0x2,
		0x2,
		0x2,
		0x15c,
		0x15d,
		0x7,
		0x7,
		0x2,
		0x2,
		0x15d,
		0x15f,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x15e,
		0x160,
		0x5,
		0x42,
		0x22,
		0x2,
		0x15f,
		0x15e,
		0x3,
		0x2,
		0x2,
		0x2,
		0x15f,
		0x160,
		0x3,
		0x2,
		0x2,
		0x2,
		0x160,
		0x168,
		0x3,
		0x2,
		0x2,
		0x2,
		0x161,
		0x162,
		0x7,
		0x3,
		0x2,
		0x2,
		0x162,
		0x164,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x163,
		0x165,
		0x5,
		0x42,
		0x22,
		0x2,
		0x164,
		0x163,
		0x3,
		0x2,
		0x2,
		0x2,
		0x164,
		0x165,
		0x3,
		0x2,
		0x2,
		0x2,
		0x165,
		0x167,
		0x3,
		0x2,
		0x2,
		0x2,
		0x166,
		0x161,
		0x3,
		0x2,
		0x2,
		0x2,
		0x167,
		0x16a,
		0x3,
		0x2,
		0x2,
		0x2,
		0x168,
		0x166,
		0x3,
		0x2,
		0x2,
		0x2,
		0x168,
		0x169,
		0x3,
		0x2,
		0x2,
		0x2,
		0x169,
		0x16b,
		0x3,
		0x2,
		0x2,
		0x2,
		0x16a,
		0x168,
		0x3,
		0x2,
		0x2,
		0x2,
		0x16b,
		0x16c,
		0x7,
		0x8,
		0x2,
		0x2,
		0x16c,
		0x16d,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x16d,
		0x19,
		0x3,
		0x2,
		0x2,
		0x2,
		0x16e,
		0x16f,
		0x7,
		0x5,
		0x2,
		0x2,
		0x16f,
		0x170,
		0x5,
		0x9c,
		0x4f,
		0x2,
		0x170,
		0x171,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x171,
		0x1b,
		0x3,
		0x2,
		0x2,
		0x2,
		0x172,
		0x179,
		0x5,
		0x1e,
		0x10,
		0x2,
		0x173,
		0x174,
		0x7,
		0x2a,
		0x2,
		0x2,
		0x174,
		0x175,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x175,
		0x176,
		0x5,
		0x1e,
		0x10,
		0x2,
		0x176,
		0x178,
		0x3,
		0x2,
		0x2,
		0x2,
		0x177,
		0x173,
		0x3,
		0x2,
		0x2,
		0x2,
		0x178,
		0x17b,
		0x3,
		0x2,
		0x2,
		0x2,
		0x179,
		0x177,
		0x3,
		0x2,
		0x2,
		0x2,
		0x179,
		0x17a,
		0x3,
		0x2,
		0x2,
		0x2,
		0x17a,
		0x1d,
		0x3,
		0x2,
		0x2,
		0x2,
		0x17b,
		0x179,
		0x3,
		0x2,
		0x2,
		0x2,
		0x17c,
		0x17d,
		0x5,
		0x22,
		0x12,
		0x2,
		0x17d,
		0x184,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x17e,
		0x17f,
		0x5,
		0x20,
		0x11,
		0x2,
		0x17f,
		0x180,
		0x5,
		0x22,
		0x12,
		0x2,
		0x180,
		0x181,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x181,
		0x183,
		0x3,
		0x2,
		0x2,
		0x2,
		0x182,
		0x17e,
		0x3,
		0x2,
		0x2,
		0x2,
		0x183,
		0x186,
		0x3,
		0x2,
		0x2,
		0x2,
		0x184,
		0x182,
		0x3,
		0x2,
		0x2,
		0x2,
		0x184,
		0x185,
		0x3,
		0x2,
		0x2,
		0x2,
		0x185,
		0x1f,
		0x3,
		0x2,
		0x2,
		0x2,
		0x186,
		0x184,
		0x3,
		0x2,
		0x2,
		0x2,
		0x187,
		0x188,
		0x7,
		0x27,
		0x2,
		0x2,
		0x188,
		0x190,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x189,
		0x18a,
		0x7,
		0x29,
		0x2,
		0x2,
		0x18a,
		0x190,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x18b,
		0x18c,
		0x7,
		0x2b,
		0x2,
		0x2,
		0x18c,
		0x190,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x18d,
		0x18e,
		0x7,
		0x13,
		0x2,
		0x2,
		0x18e,
		0x190,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x18f,
		0x187,
		0x3,
		0x2,
		0x2,
		0x2,
		0x18f,
		0x189,
		0x3,
		0x2,
		0x2,
		0x2,
		0x18f,
		0x18b,
		0x3,
		0x2,
		0x2,
		0x2,
		0x18f,
		0x18d,
		0x3,
		0x2,
		0x2,
		0x2,
		0x190,
		0x21,
		0x3,
		0x2,
		0x2,
		0x2,
		0x191,
		0x194,
		0x5,
		0x24,
		0x13,
		0x2,
		0x192,
		0x194,
		0x5,
		0x2a,
		0x16,
		0x2,
		0x193,
		0x191,
		0x3,
		0x2,
		0x2,
		0x2,
		0x193,
		0x192,
		0x3,
		0x2,
		0x2,
		0x2,
		0x194,
		0x19c,
		0x3,
		0x2,
		0x2,
		0x2,
		0x195,
		0x19b,
		0x7,
		0x18,
		0x2,
		0x2,
		0x196,
		0x19b,
		0x5,
		0x2c,
		0x17,
		0x2,
		0x197,
		0x19b,
		0x5,
		0x2e,
		0x18,
		0x2,
		0x198,
		0x19b,
		0x5,
		0x30,
		0x19,
		0x2,
		0x199,
		0x19b,
		0x5,
		0x36,
		0x1c,
		0x2,
		0x19a,
		0x195,
		0x3,
		0x2,
		0x2,
		0x2,
		0x19a,
		0x196,
		0x3,
		0x2,
		0x2,
		0x2,
		0x19a,
		0x197,
		0x3,
		0x2,
		0x2,
		0x2,
		0x19a,
		0x198,
		0x3,
		0x2,
		0x2,
		0x2,
		0x19a,
		0x199,
		0x3,
		0x2,
		0x2,
		0x2,
		0x19b,
		0x19e,
		0x3,
		0x2,
		0x2,
		0x2,
		0x19c,
		0x19a,
		0x3,
		0x2,
		0x2,
		0x2,
		0x19c,
		0x19d,
		0x3,
		0x2,
		0x2,
		0x2,
		0x19d,
		0x1a9,
		0x3,
		0x2,
		0x2,
		0x2,
		0x19e,
		0x19c,
		0x3,
		0x2,
		0x2,
		0x2,
		0x19f,
		0x1a5,
		0x7,
		0x18,
		0x2,
		0x2,
		0x1a0,
		0x1a5,
		0x5,
		0x2c,
		0x17,
		0x2,
		0x1a1,
		0x1a5,
		0x5,
		0x2e,
		0x18,
		0x2,
		0x1a2,
		0x1a5,
		0x5,
		0x30,
		0x19,
		0x2,
		0x1a3,
		0x1a5,
		0x5,
		0x36,
		0x1c,
		0x2,
		0x1a4,
		0x19f,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1a4,
		0x1a0,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1a4,
		0x1a1,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1a4,
		0x1a2,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1a4,
		0x1a3,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1a5,
		0x1a6,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1a6,
		0x1a4,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1a6,
		0x1a7,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1a7,
		0x1a9,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1a8,
		0x193,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1a8,
		0x1a4,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1a9,
		0x23,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1aa,
		0x1ac,
		0x5,
		0x26,
		0x14,
		0x2,
		0x1ab,
		0x1aa,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1ab,
		0x1ac,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1ac,
		0x1ad,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1ad,
		0x1ae,
		0x5,
		0x28,
		0x15,
		0x2,
		0x1ae,
		0x25,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1af,
		0x1b2,
		0x5,
		0x9c,
		0x4f,
		0x2,
		0x1b0,
		0x1b2,
		0x7,
		0x9,
		0x2,
		0x2,
		0x1b1,
		0x1af,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1b1,
		0x1b0,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1b1,
		0x1b2,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1b2,
		0x1b3,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1b3,
		0x1b4,
		0x7,
		0xa,
		0x2,
		0x2,
		0x1b4,
		0x27,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1b5,
		0x1b6,
		0x5,
		0x9c,
		0x4f,
		0x2,
		0x1b6,
		0x29,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1b7,
		0x1b9,
		0x5,
		0x26,
		0x14,
		0x2,
		0x1b8,
		0x1b7,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1b8,
		0x1b9,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1b9,
		0x1ba,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1ba,
		0x1bb,
		0x7,
		0x9,
		0x2,
		0x2,
		0x1bb,
		0x2b,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1bc,
		0x1bd,
		0x7,
		0xb,
		0x2,
		0x2,
		0x1bd,
		0x1be,
		0x5,
		0x9c,
		0x4f,
		0x2,
		0x1be,
		0x2d,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1bf,
		0x1c0,
		0x7,
		0xc,
		0x2,
		0x2,
		0x1c0,
		0x1c2,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x1c1,
		0x1c3,
		0x5,
		0x26,
		0x14,
		0x2,
		0x1c2,
		0x1c1,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1c2,
		0x1c3,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1c3,
		0x1c4,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1c4,
		0x1c5,
		0x5,
		0x9c,
		0x4f,
		0x2,
		0x1c5,
		0x1ce,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x1c6,
		0x1c7,
		0x9,
		0x5,
		0x2,
		0x2,
		0x1c7,
		0x1ca,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x1c8,
		0x1cb,
		0x5,
		0x9c,
		0x4f,
		0x2,
		0x1c9,
		0x1cb,
		0x7,
		0x2e,
		0x2,
		0x2,
		0x1ca,
		0x1c8,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1ca,
		0x1c9,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1cb,
		0x1cc,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1cc,
		0x1cd,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x1cd,
		0x1cf,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1ce,
		0x1c6,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1ce,
		0x1cf,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1cf,
		0x1d0,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1d0,
		0x1d1,
		0x7,
		0xe,
		0x2,
		0x2,
		0x1d1,
		0x2f,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1d2,
		0x1d4,
		0x7,
		0x5,
		0x2,
		0x2,
		0x1d3,
		0x1d5,
		0x7,
		0x5,
		0x2,
		0x2,
		0x1d4,
		0x1d3,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1d4,
		0x1d5,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1d5,
		0x1d8,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1d6,
		0x1d9,
		0x5,
		0x9c,
		0x4f,
		0x2,
		0x1d7,
		0x1d9,
		0x5,
		0x32,
		0x1a,
		0x2,
		0x1d8,
		0x1d6,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1d8,
		0x1d7,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1d9,
		0x31,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1da,
		0x1db,
		0x7,
		0x40,
		0x2,
		0x2,
		0x1db,
		0x1dc,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x1dc,
		0x1dd,
		0x5,
		0x34,
		0x1b,
		0x2,
		0x1dd,
		0x1de,
		0x7,
		0x6,
		0x2,
		0x2,
		0x1de,
		0x33,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1df,
		0x1e7,
		0x7,
		0x27,
		0x2,
		0x2,
		0x1e0,
		0x1e7,
		0x7,
		0x28,
		0x2,
		0x2,
		0x1e1,
		0x1e7,
		0x7,
		0x25,
		0x2,
		0x2,
		0x1e2,
		0x1e7,
		0x7,
		0x26,
		0x2,
		0x2,
		0x1e3,
		0x1e7,
		0x7,
		0x2d,
		0x2,
		0x2,
		0x1e4,
		0x1e7,
		0x7,
		0x2e,
		0x2,
		0x2,
		0x1e5,
		0x1e7,
		0x5,
		0x9c,
		0x4f,
		0x2,
		0x1e6,
		0x1df,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1e6,
		0x1e0,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1e6,
		0x1e1,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1e6,
		0x1e2,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1e6,
		0x1e3,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1e6,
		0x1e4,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1e6,
		0x1e5,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1e7,
		0x1e8,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1e8,
		0x1ea,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x1e9,
		0x1e6,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1ea,
		0x1eb,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1eb,
		0x1e9,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1eb,
		0x1ec,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1ec,
		0x35,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1ed,
		0x1ee,
		0x7,
		0x2c,
		0x2,
		0x2,
		0x1ee,
		0x1ef,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x1ef,
		0x1f0,
		0x5,
		0x38,
		0x1d,
		0x2,
		0x1f0,
		0x1f1,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x1f1,
		0x1f2,
		0x7,
		0x6,
		0x2,
		0x2,
		0x1f2,
		0x37,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1f3,
		0x1fa,
		0x5,
		0x24,
		0x13,
		0x2,
		0x1f4,
		0x1fa,
		0x5,
		0x2a,
		0x16,
		0x2,
		0x1f5,
		0x1fa,
		0x7,
		0x18,
		0x2,
		0x2,
		0x1f6,
		0x1fa,
		0x5,
		0x2c,
		0x17,
		0x2,
		0x1f7,
		0x1fa,
		0x5,
		0x2e,
		0x18,
		0x2,
		0x1f8,
		0x1fa,
		0x5,
		0x30,
		0x19,
		0x2,
		0x1f9,
		0x1f3,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1f9,
		0x1f4,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1f9,
		0x1f5,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1f9,
		0x1f6,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1f9,
		0x1f7,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1f9,
		0x1f8,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1fa,
		0x39,
		0x3,
		0x2,
		0x2,
		0x2,
		0x1fb,
		0x1fc,
		0x7,
		0xf,
		0x2,
		0x2,
		0x1fc,
		0x204,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x1fd,
		0x1fe,
		0x7,
		0x2a,
		0x2,
		0x2,
		0x1fe,
		0x204,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x1ff,
		0x200,
		0x7,
		0x13,
		0x2,
		0x2,
		0x200,
		0x204,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x201,
		0x202,
		0x7,
		0xd,
		0x2,
		0x2,
		0x202,
		0x204,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x203,
		0x1fb,
		0x3,
		0x2,
		0x2,
		0x2,
		0x203,
		0x1fd,
		0x3,
		0x2,
		0x2,
		0x2,
		0x203,
		0x1ff,
		0x3,
		0x2,
		0x2,
		0x2,
		0x203,
		0x201,
		0x3,
		0x2,
		0x2,
		0x2,
		0x204,
		0x3b,
		0x3,
		0x2,
		0x2,
		0x2,
		0x205,
		0x206,
		0x5,
		0x9c,
		0x4f,
		0x2,
		0x206,
		0x207,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x207,
		0x20f,
		0x3,
		0x2,
		0x2,
		0x2,
		0x208,
		0x209,
		0x7,
		0x3d,
		0x2,
		0x2,
		0x209,
		0x20f,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x20a,
		0x20b,
		0x7,
		0x9,
		0x2,
		0x2,
		0x20b,
		0x20f,
		0x5,
		0x9c,
		0x4f,
		0x2,
		0x20c,
		0x20d,
		0x7,
		0x10,
		0x2,
		0x2,
		0x20d,
		0x20f,
		0x5,
		0x9c,
		0x4f,
		0x2,
		0x20e,
		0x205,
		0x3,
		0x2,
		0x2,
		0x2,
		0x20e,
		0x208,
		0x3,
		0x2,
		0x2,
		0x2,
		0x20e,
		0x20a,
		0x3,
		0x2,
		0x2,
		0x2,
		0x20e,
		0x20c,
		0x3,
		0x2,
		0x2,
		0x2,
		0x20f,
		0x3d,
		0x3,
		0x2,
		0x2,
		0x2,
		0x210,
		0x211,
		0x5,
		0x1c,
		0xf,
		0x2,
		0x211,
		0x212,
		0x7,
		0x7,
		0x2,
		0x2,
		0x212,
		0x214,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x213,
		0x215,
		0x5,
		0x40,
		0x21,
		0x2,
		0x214,
		0x213,
		0x3,
		0x2,
		0x2,
		0x2,
		0x214,
		0x215,
		0x3,
		0x2,
		0x2,
		0x2,
		0x215,
		0x216,
		0x3,
		0x2,
		0x2,
		0x2,
		0x216,
		0x217,
		0x7,
		0x8,
		0x2,
		0x2,
		0x217,
		0x218,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x218,
		0x228,
		0x3,
		0x2,
		0x2,
		0x2,
		0x219,
		0x21b,
		0x5,
		0x5a,
		0x2e,
		0x2,
		0x21a,
		0x219,
		0x3,
		0x2,
		0x2,
		0x2,
		0x21b,
		0x21e,
		0x3,
		0x2,
		0x2,
		0x2,
		0x21c,
		0x21a,
		0x3,
		0x2,
		0x2,
		0x2,
		0x21c,
		0x21d,
		0x3,
		0x2,
		0x2,
		0x2,
		0x21d,
		0x21f,
		0x3,
		0x2,
		0x2,
		0x2,
		0x21e,
		0x21c,
		0x3,
		0x2,
		0x2,
		0x2,
		0x21f,
		0x220,
		0x7,
		0x7,
		0x2,
		0x2,
		0x220,
		0x222,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x221,
		0x223,
		0x5,
		0x40,
		0x21,
		0x2,
		0x222,
		0x221,
		0x3,
		0x2,
		0x2,
		0x2,
		0x222,
		0x223,
		0x3,
		0x2,
		0x2,
		0x2,
		0x223,
		0x224,
		0x3,
		0x2,
		0x2,
		0x2,
		0x224,
		0x225,
		0x7,
		0x8,
		0x2,
		0x2,
		0x225,
		0x226,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x226,
		0x228,
		0x3,
		0x2,
		0x2,
		0x2,
		0x227,
		0x210,
		0x3,
		0x2,
		0x2,
		0x2,
		0x227,
		0x21c,
		0x3,
		0x2,
		0x2,
		0x2,
		0x228,
		0x3f,
		0x3,
		0x2,
		0x2,
		0x2,
		0x229,
		0x22a,
		0x7,
		0x3,
		0x2,
		0x2,
		0x22a,
		0x22c,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x22b,
		0x229,
		0x3,
		0x2,
		0x2,
		0x2,
		0x22c,
		0x22f,
		0x3,
		0x2,
		0x2,
		0x2,
		0x22d,
		0x22b,
		0x3,
		0x2,
		0x2,
		0x2,
		0x22d,
		0x22e,
		0x3,
		0x2,
		0x2,
		0x2,
		0x22e,
		0x230,
		0x3,
		0x2,
		0x2,
		0x2,
		0x22f,
		0x22d,
		0x3,
		0x2,
		0x2,
		0x2,
		0x230,
		0x231,
		0x5,
		0x42,
		0x22,
		0x2,
		0x231,
		0x239,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x232,
		0x233,
		0x7,
		0x3,
		0x2,
		0x2,
		0x233,
		0x235,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x234,
		0x236,
		0x5,
		0x42,
		0x22,
		0x2,
		0x235,
		0x234,
		0x3,
		0x2,
		0x2,
		0x2,
		0x235,
		0x236,
		0x3,
		0x2,
		0x2,
		0x2,
		0x236,
		0x238,
		0x3,
		0x2,
		0x2,
		0x2,
		0x237,
		0x232,
		0x3,
		0x2,
		0x2,
		0x2,
		0x238,
		0x23b,
		0x3,
		0x2,
		0x2,
		0x2,
		0x239,
		0x237,
		0x3,
		0x2,
		0x2,
		0x2,
		0x239,
		0x23a,
		0x3,
		0x2,
		0x2,
		0x2,
		0x23a,
		0x41,
		0x3,
		0x2,
		0x2,
		0x2,
		0x23b,
		0x239,
		0x3,
		0x2,
		0x2,
		0x2,
		0x23c,
		0x23d,
		0x5,
		0x3c,
		0x1f,
		0x2,
		0x23d,
		0x23e,
		0x7,
		0x5,
		0x2,
		0x2,
		0x23e,
		0x23f,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x23f,
		0x241,
		0x5,
		0x48,
		0x25,
		0x2,
		0x240,
		0x242,
		0x5,
		0x44,
		0x23,
		0x2,
		0x241,
		0x240,
		0x3,
		0x2,
		0x2,
		0x2,
		0x241,
		0x242,
		0x3,
		0x2,
		0x2,
		0x2,
		0x242,
		0x249,
		0x3,
		0x2,
		0x2,
		0x2,
		0x243,
		0x244,
		0x5,
		0x3c,
		0x1f,
		0x2,
		0x244,
		0x245,
		0x7,
		0x5,
		0x2,
		0x2,
		0x245,
		0x246,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x246,
		0x247,
		0x5,
		0x46,
		0x24,
		0x2,
		0x247,
		0x249,
		0x3,
		0x2,
		0x2,
		0x2,
		0x248,
		0x23c,
		0x3,
		0x2,
		0x2,
		0x2,
		0x248,
		0x243,
		0x3,
		0x2,
		0x2,
		0x2,
		0x249,
		0x43,
		0x3,
		0x2,
		0x2,
		0x2,
		0x24a,
		0x24b,
		0x7,
		0x1e,
		0x2,
		0x2,
		0x24b,
		0x24c,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x24c,
		0x45,
		0x3,
		0x2,
		0x2,
		0x2,
		0x24d,
		0x253,
		0x5,
		0x5a,
		0x2e,
		0x2,
		0x24e,
		0x253,
		0x5,
		0x62,
		0x32,
		0x2,
		0x24f,
		0x250,
		0x5,
		0x5e,
		0x30,
		0x2,
		0x250,
		0x251,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x251,
		0x253,
		0x3,
		0x2,
		0x2,
		0x2,
		0x252,
		0x24d,
		0x3,
		0x2,
		0x2,
		0x2,
		0x252,
		0x24e,
		0x3,
		0x2,
		0x2,
		0x2,
		0x252,
		0x24f,
		0x3,
		0x2,
		0x2,
		0x2,
		0x253,
		0x254,
		0x3,
		0x2,
		0x2,
		0x2,
		0x254,
		0x252,
		0x3,
		0x2,
		0x2,
		0x2,
		0x254,
		0x255,
		0x3,
		0x2,
		0x2,
		0x2,
		0x255,
		0x47,
		0x3,
		0x2,
		0x2,
		0x2,
		0x256,
		0x25d,
		0x5,
		0x4a,
		0x26,
		0x2,
		0x257,
		0x259,
		0x5,
		0x3a,
		0x1e,
		0x2,
		0x258,
		0x257,
		0x3,
		0x2,
		0x2,
		0x2,
		0x258,
		0x259,
		0x3,
		0x2,
		0x2,
		0x2,
		0x259,
		0x25a,
		0x3,
		0x2,
		0x2,
		0x2,
		0x25a,
		0x25c,
		0x5,
		0x4a,
		0x26,
		0x2,
		0x25b,
		0x258,
		0x3,
		0x2,
		0x2,
		0x2,
		0x25c,
		0x25f,
		0x3,
		0x2,
		0x2,
		0x2,
		0x25d,
		0x25b,
		0x3,
		0x2,
		0x2,
		0x2,
		0x25d,
		0x25e,
		0x3,
		0x2,
		0x2,
		0x2,
		0x25e,
		0x49,
		0x3,
		0x2,
		0x2,
		0x2,
		0x25f,
		0x25d,
		0x3,
		0x2,
		0x2,
		0x2,
		0x260,
		0x261,
		0x5,
		0x52,
		0x2a,
		0x2,
		0x261,
		0x262,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x262,
		0x27b,
		0x3,
		0x2,
		0x2,
		0x2,
		0x263,
		0x264,
		0x5,
		0x54,
		0x2b,
		0x2,
		0x264,
		0x265,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x265,
		0x27b,
		0x3,
		0x2,
		0x2,
		0x2,
		0x266,
		0x267,
		0x5,
		0x56,
		0x2c,
		0x2,
		0x267,
		0x268,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x268,
		0x27b,
		0x3,
		0x2,
		0x2,
		0x2,
		0x269,
		0x26a,
		0x7,
		0x2e,
		0x2,
		0x2,
		0x26a,
		0x27b,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x26b,
		0x26c,
		0x7,
		0x21,
		0x2,
		0x2,
		0x26c,
		0x27b,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x26d,
		0x26e,
		0x5,
		0x9c,
		0x4f,
		0x2,
		0x26e,
		0x26f,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x26f,
		0x27b,
		0x3,
		0x2,
		0x2,
		0x2,
		0x270,
		0x27b,
		0x5,
		0x78,
		0x3d,
		0x2,
		0x271,
		0x272,
		0x7,
		0x20,
		0x2,
		0x2,
		0x272,
		0x27b,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x273,
		0x27b,
		0x5,
		0x50,
		0x29,
		0x2,
		0x274,
		0x27b,
		0x5,
		0x7a,
		0x3e,
		0x2,
		0x275,
		0x27b,
		0x5,
		0x4c,
		0x27,
		0x2,
		0x276,
		0x277,
		0x5,
		0x58,
		0x2d,
		0x2,
		0x277,
		0x278,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x278,
		0x27b,
		0x3,
		0x2,
		0x2,
		0x2,
		0x279,
		0x27b,
		0x5,
		0x4e,
		0x28,
		0x2,
		0x27a,
		0x260,
		0x3,
		0x2,
		0x2,
		0x2,
		0x27a,
		0x263,
		0x3,
		0x2,
		0x2,
		0x2,
		0x27a,
		0x266,
		0x3,
		0x2,
		0x2,
		0x2,
		0x27a,
		0x269,
		0x3,
		0x2,
		0x2,
		0x2,
		0x27a,
		0x26b,
		0x3,
		0x2,
		0x2,
		0x2,
		0x27a,
		0x26d,
		0x3,
		0x2,
		0x2,
		0x2,
		0x27a,
		0x270,
		0x3,
		0x2,
		0x2,
		0x2,
		0x27a,
		0x271,
		0x3,
		0x2,
		0x2,
		0x2,
		0x27a,
		0x273,
		0x3,
		0x2,
		0x2,
		0x2,
		0x27a,
		0x274,
		0x3,
		0x2,
		0x2,
		0x2,
		0x27a,
		0x275,
		0x3,
		0x2,
		0x2,
		0x2,
		0x27a,
		0x276,
		0x3,
		0x2,
		0x2,
		0x2,
		0x27a,
		0x279,
		0x3,
		0x2,
		0x2,
		0x2,
		0x27b,
		0x4b,
		0x3,
		0x2,
		0x2,
		0x2,
		0x27c,
		0x27d,
		0x7,
		0x40,
		0x2,
		0x2,
		0x27d,
		0x27e,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x27e,
		0x27f,
		0x5,
		0x48,
		0x25,
		0x2,
		0x27f,
		0x280,
		0x7,
		0x6,
		0x2,
		0x2,
		0x280,
		0x281,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x281,
		0x4d,
		0x3,
		0x2,
		0x2,
		0x2,
		0x282,
		0x283,
		0x7,
		0x3c,
		0x2,
		0x2,
		0x283,
		0x284,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x284,
		0x285,
		0x5,
		0x48,
		0x25,
		0x2,
		0x285,
		0x286,
		0x7,
		0x6,
		0x2,
		0x2,
		0x286,
		0x287,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x287,
		0x4f,
		0x3,
		0x2,
		0x2,
		0x2,
		0x288,
		0x289,
		0x7,
		0x18,
		0x2,
		0x2,
		0x289,
		0x28a,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x28a,
		0x51,
		0x3,
		0x2,
		0x2,
		0x2,
		0x28b,
		0x28d,
		0x9,
		0x6,
		0x2,
		0x2,
		0x28c,
		0x28b,
		0x3,
		0x2,
		0x2,
		0x2,
		0x28c,
		0x28d,
		0x3,
		0x2,
		0x2,
		0x2,
		0x28d,
		0x28e,
		0x3,
		0x2,
		0x2,
		0x2,
		0x28e,
		0x28f,
		0x7,
		0x2d,
		0x2,
		0x2,
		0x28f,
		0x53,
		0x3,
		0x2,
		0x2,
		0x2,
		0x290,
		0x292,
		0x9,
		0x6,
		0x2,
		0x2,
		0x291,
		0x290,
		0x3,
		0x2,
		0x2,
		0x2,
		0x291,
		0x292,
		0x3,
		0x2,
		0x2,
		0x2,
		0x292,
		0x293,
		0x3,
		0x2,
		0x2,
		0x2,
		0x293,
		0x294,
		0x7,
		0x1f,
		0x2,
		0x2,
		0x294,
		0x55,
		0x3,
		0x2,
		0x2,
		0x2,
		0x295,
		0x297,
		0x9,
		0x6,
		0x2,
		0x2,
		0x296,
		0x295,
		0x3,
		0x2,
		0x2,
		0x2,
		0x296,
		0x297,
		0x3,
		0x2,
		0x2,
		0x2,
		0x297,
		0x298,
		0x3,
		0x2,
		0x2,
		0x2,
		0x298,
		0x299,
		0x7,
		0x25,
		0x2,
		0x2,
		0x299,
		0x57,
		0x3,
		0x2,
		0x2,
		0x2,
		0x29a,
		0x29c,
		0x9,
		0x6,
		0x2,
		0x2,
		0x29b,
		0x29a,
		0x3,
		0x2,
		0x2,
		0x2,
		0x29b,
		0x29c,
		0x3,
		0x2,
		0x2,
		0x2,
		0x29c,
		0x29d,
		0x3,
		0x2,
		0x2,
		0x2,
		0x29d,
		0x29e,
		0x7,
		0x26,
		0x2,
		0x2,
		0x29e,
		0x59,
		0x3,
		0x2,
		0x2,
		0x2,
		0x29f,
		0x2a0,
		0x5,
		0x9c,
		0x4f,
		0x2,
		0x2a0,
		0x2a1,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x2a1,
		0x2e1,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2a2,
		0x2a3,
		0x5,
		0x52,
		0x2a,
		0x2,
		0x2a3,
		0x2a4,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x2a4,
		0x2e1,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2a5,
		0x2a6,
		0x5,
		0x54,
		0x2b,
		0x2,
		0x2a6,
		0x2a7,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x2a7,
		0x2e1,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2a8,
		0x2a9,
		0x5,
		0x56,
		0x2c,
		0x2,
		0x2a9,
		0x2aa,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x2aa,
		0x2e1,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2ab,
		0x2ac,
		0x5,
		0x58,
		0x2d,
		0x2,
		0x2ac,
		0x2ad,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x2ad,
		0x2e1,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2ae,
		0x2af,
		0x7,
		0x2e,
		0x2,
		0x2,
		0x2af,
		0x2e1,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x2b0,
		0x2b1,
		0x7,
		0x20,
		0x2,
		0x2,
		0x2b1,
		0x2e1,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x2b2,
		0x2b3,
		0x7,
		0x18,
		0x2,
		0x2,
		0x2b3,
		0x2e1,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x2b4,
		0x2b5,
		0x7,
		0x21,
		0x2,
		0x2,
		0x2b5,
		0x2e1,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x2b6,
		0x2b7,
		0x7,
		0x16,
		0x2,
		0x2,
		0x2b7,
		0x2e1,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x2b8,
		0x2b9,
		0x7,
		0x17,
		0x2,
		0x2,
		0x2b9,
		0x2e1,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x2ba,
		0x2bb,
		0x7,
		0x5,
		0x2,
		0x2,
		0x2bb,
		0x2e1,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x2bc,
		0x2bd,
		0x7,
		0x40,
		0x2,
		0x2,
		0x2bd,
		0x2c2,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x2be,
		0x2c1,
		0x5,
		0x5a,
		0x2e,
		0x2,
		0x2bf,
		0x2c1,
		0x5,
		0x60,
		0x31,
		0x2,
		0x2c0,
		0x2be,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2c0,
		0x2bf,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2c1,
		0x2c4,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2c2,
		0x2c0,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2c2,
		0x2c3,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2c3,
		0x2c5,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2c4,
		0x2c2,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2c5,
		0x2c6,
		0x7,
		0x6,
		0x2,
		0x2,
		0x2c6,
		0x2c7,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x2c7,
		0x2e1,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2c8,
		0x2c9,
		0x7,
		0x4,
		0x2,
		0x2,
		0x2c9,
		0x2ce,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x2ca,
		0x2cd,
		0x5,
		0x5a,
		0x2e,
		0x2,
		0x2cb,
		0x2cd,
		0x5,
		0x60,
		0x31,
		0x2,
		0x2cc,
		0x2ca,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2cc,
		0x2cb,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2cd,
		0x2d0,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2ce,
		0x2cc,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2ce,
		0x2cf,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2cf,
		0x2d1,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2d0,
		0x2ce,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2d1,
		0x2d2,
		0x7,
		0x6,
		0x2,
		0x2,
		0x2d2,
		0x2d3,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x2d3,
		0x2e1,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2d4,
		0x2d5,
		0x7,
		0xc,
		0x2,
		0x2,
		0x2d5,
		0x2da,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x2d6,
		0x2d9,
		0x5,
		0x5a,
		0x2e,
		0x2,
		0x2d7,
		0x2d9,
		0x5,
		0x60,
		0x31,
		0x2,
		0x2d8,
		0x2d6,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2d8,
		0x2d7,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2d9,
		0x2dc,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2da,
		0x2d8,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2da,
		0x2db,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2db,
		0x2dd,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2dc,
		0x2da,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2dd,
		0x2de,
		0x7,
		0xe,
		0x2,
		0x2,
		0x2de,
		0x2df,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x2df,
		0x2e1,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2e0,
		0x29f,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2e0,
		0x2a2,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2e0,
		0x2a5,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2e0,
		0x2a8,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2e0,
		0x2ab,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2e0,
		0x2ae,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2e0,
		0x2b0,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2e0,
		0x2b2,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2e0,
		0x2b4,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2e0,
		0x2b6,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2e0,
		0x2b8,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2e0,
		0x2ba,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2e0,
		0x2bc,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2e0,
		0x2c8,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2e0,
		0x2d4,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2e1,
		0x5b,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2e2,
		0x2e3,
		0x5,
		0x5e,
		0x30,
		0x2,
		0x2e3,
		0x2e7,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x2e4,
		0x2e6,
		0x5,
		0x5a,
		0x2e,
		0x2,
		0x2e5,
		0x2e4,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2e6,
		0x2e9,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2e7,
		0x2e5,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2e7,
		0x2e8,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2e8,
		0x2ed,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2e9,
		0x2e7,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2ea,
		0x2ee,
		0x5,
		0x62,
		0x32,
		0x2,
		0x2eb,
		0x2ec,
		0x7,
		0x3,
		0x2,
		0x2,
		0x2ec,
		0x2ee,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x2ed,
		0x2ea,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2ed,
		0x2eb,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2ee,
		0x5d,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2ef,
		0x2f0,
		0x7,
		0x11,
		0x2,
		0x2,
		0x2f0,
		0x2f1,
		0x5,
		0x9c,
		0x4f,
		0x2,
		0x2f1,
		0x5f,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2f2,
		0x2fd,
		0x5,
		0x62,
		0x32,
		0x2,
		0x2f3,
		0x2f4,
		0x5,
		0x5e,
		0x30,
		0x2,
		0x2f4,
		0x2f5,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x2f5,
		0x2fd,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2f6,
		0x2f7,
		0x7,
		0x3,
		0x2,
		0x2,
		0x2f7,
		0x2fd,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x2f8,
		0x2f9,
		0x7,
		0x14,
		0x2,
		0x2,
		0x2f9,
		0x2fd,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x2fa,
		0x2fb,
		0x7,
		0x15,
		0x2,
		0x2,
		0x2fb,
		0x2fd,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x2fc,
		0x2f2,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2fc,
		0x2f3,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2fc,
		0x2f6,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2fc,
		0x2f8,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2fc,
		0x2fa,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2fd,
		0x61,
		0x3,
		0x2,
		0x2,
		0x2,
		0x2fe,
		0x2ff,
		0x7,
		0x7,
		0x2,
		0x2,
		0x2ff,
		0x30b,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x300,
		0x30a,
		0x5,
		0x40,
		0x21,
		0x2,
		0x301,
		0x30a,
		0x5,
		0x64,
		0x33,
		0x2,
		0x302,
		0x30a,
		0x5,
		0x5a,
		0x2e,
		0x2,
		0x303,
		0x30a,
		0x5,
		0x62,
		0x32,
		0x2,
		0x304,
		0x305,
		0x5,
		0x5e,
		0x30,
		0x2,
		0x305,
		0x306,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x306,
		0x30a,
		0x3,
		0x2,
		0x2,
		0x2,
		0x307,
		0x308,
		0x7,
		0x3,
		0x2,
		0x2,
		0x308,
		0x30a,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x309,
		0x300,
		0x3,
		0x2,
		0x2,
		0x2,
		0x309,
		0x301,
		0x3,
		0x2,
		0x2,
		0x2,
		0x309,
		0x302,
		0x3,
		0x2,
		0x2,
		0x2,
		0x309,
		0x303,
		0x3,
		0x2,
		0x2,
		0x2,
		0x309,
		0x304,
		0x3,
		0x2,
		0x2,
		0x2,
		0x309,
		0x307,
		0x3,
		0x2,
		0x2,
		0x2,
		0x30a,
		0x30d,
		0x3,
		0x2,
		0x2,
		0x2,
		0x30b,
		0x309,
		0x3,
		0x2,
		0x2,
		0x2,
		0x30b,
		0x30c,
		0x3,
		0x2,
		0x2,
		0x2,
		0x30c,
		0x30e,
		0x3,
		0x2,
		0x2,
		0x2,
		0x30d,
		0x30b,
		0x3,
		0x2,
		0x2,
		0x2,
		0x30e,
		0x30f,
		0x7,
		0x8,
		0x2,
		0x2,
		0x30f,
		0x310,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x310,
		0x63,
		0x3,
		0x2,
		0x2,
		0x2,
		0x311,
		0x31c,
		0x5,
		0x3e,
		0x20,
		0x2,
		0x312,
		0x31c,
		0x5,
		0xc,
		0x7,
		0x2,
		0x313,
		0x31c,
		0x5,
		0x18,
		0xd,
		0x2,
		0x314,
		0x31c,
		0x5,
		0x82,
		0x42,
		0x2,
		0x315,
		0x31c,
		0x5,
		0x86,
		0x44,
		0x2,
		0x316,
		0x31c,
		0x5,
		0x68,
		0x35,
		0x2,
		0x317,
		0x31c,
		0x5,
		0x8c,
		0x47,
		0x2,
		0x318,
		0x31c,
		0x5,
		0x8e,
		0x48,
		0x2,
		0x319,
		0x31c,
		0x5,
		0x90,
		0x49,
		0x2,
		0x31a,
		0x31c,
		0x5,
		0x5c,
		0x2f,
		0x2,
		0x31b,
		0x311,
		0x3,
		0x2,
		0x2,
		0x2,
		0x31b,
		0x312,
		0x3,
		0x2,
		0x2,
		0x2,
		0x31b,
		0x313,
		0x3,
		0x2,
		0x2,
		0x2,
		0x31b,
		0x314,
		0x3,
		0x2,
		0x2,
		0x2,
		0x31b,
		0x315,
		0x3,
		0x2,
		0x2,
		0x2,
		0x31b,
		0x316,
		0x3,
		0x2,
		0x2,
		0x2,
		0x31b,
		0x317,
		0x3,
		0x2,
		0x2,
		0x2,
		0x31b,
		0x318,
		0x3,
		0x2,
		0x2,
		0x2,
		0x31b,
		0x319,
		0x3,
		0x2,
		0x2,
		0x2,
		0x31b,
		0x31a,
		0x3,
		0x2,
		0x2,
		0x2,
		0x31c,
		0x65,
		0x3,
		0x2,
		0x2,
		0x2,
		0x31d,
		0x31e,
		0x7,
		0x7,
		0x2,
		0x2,
		0x31e,
		0x322,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x31f,
		0x321,
		0x5,
		0x64,
		0x33,
		0x2,
		0x320,
		0x31f,
		0x3,
		0x2,
		0x2,
		0x2,
		0x321,
		0x324,
		0x3,
		0x2,
		0x2,
		0x2,
		0x322,
		0x320,
		0x3,
		0x2,
		0x2,
		0x2,
		0x322,
		0x323,
		0x3,
		0x2,
		0x2,
		0x2,
		0x323,
		0x325,
		0x3,
		0x2,
		0x2,
		0x2,
		0x324,
		0x322,
		0x3,
		0x2,
		0x2,
		0x2,
		0x325,
		0x326,
		0x7,
		0x8,
		0x2,
		0x2,
		0x326,
		0x327,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x327,
		0x67,
		0x3,
		0x2,
		0x2,
		0x2,
		0x328,
		0x329,
		0x7,
		0x33,
		0x2,
		0x2,
		0x329,
		0x32a,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x32a,
		0x32b,
		0x5,
		0x6a,
		0x36,
		0x2,
		0x32b,
		0x32c,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x32c,
		0x32d,
		0x5,
		0x66,
		0x34,
		0x2,
		0x32d,
		0x69,
		0x3,
		0x2,
		0x2,
		0x2,
		0x32e,
		0x333,
		0x5,
		0x6e,
		0x38,
		0x2,
		0x32f,
		0x333,
		0x5,
		0x70,
		0x39,
		0x2,
		0x330,
		0x333,
		0x5,
		0x72,
		0x3a,
		0x2,
		0x331,
		0x333,
		0x5,
		0x6c,
		0x37,
		0x2,
		0x332,
		0x32e,
		0x3,
		0x2,
		0x2,
		0x2,
		0x332,
		0x32f,
		0x3,
		0x2,
		0x2,
		0x2,
		0x332,
		0x330,
		0x3,
		0x2,
		0x2,
		0x2,
		0x332,
		0x331,
		0x3,
		0x2,
		0x2,
		0x2,
		0x333,
		0x6b,
		0x3,
		0x2,
		0x2,
		0x2,
		0x334,
		0x335,
		0x7,
		0x4,
		0x2,
		0x2,
		0x335,
		0x336,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x336,
		0x337,
		0x5,
		0x6a,
		0x36,
		0x2,
		0x337,
		0x338,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x338,
		0x339,
		0x7,
		0x6,
		0x2,
		0x2,
		0x339,
		0x33d,
		0x3,
		0x2,
		0x2,
		0x2,
		0x33a,
		0x33d,
		0x5,
		0x74,
		0x3b,
		0x2,
		0x33b,
		0x33d,
		0x5,
		0x76,
		0x3c,
		0x2,
		0x33c,
		0x334,
		0x3,
		0x2,
		0x2,
		0x2,
		0x33c,
		0x33a,
		0x3,
		0x2,
		0x2,
		0x2,
		0x33c,
		0x33b,
		0x3,
		0x2,
		0x2,
		0x2,
		0x33d,
		0x6d,
		0x3,
		0x2,
		0x2,
		0x2,
		0x33e,
		0x33f,
		0x7,
		0x23,
		0x2,
		0x2,
		0x33f,
		0x340,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x340,
		0x341,
		0x7,
		0x13,
		0x2,
		0x2,
		0x341,
		0x342,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x342,
		0x343,
		0x5,
		0x6c,
		0x37,
		0x2,
		0x343,
		0x6f,
		0x3,
		0x2,
		0x2,
		0x2,
		0x344,
		0x34e,
		0x5,
		0x6c,
		0x37,
		0x2,
		0x345,
		0x346,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x346,
		0x347,
		0x7,
		0x13,
		0x2,
		0x2,
		0x347,
		0x348,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x348,
		0x349,
		0x7,
		0x24,
		0x2,
		0x2,
		0x349,
		0x34a,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x34a,
		0x34b,
		0x7,
		0x13,
		0x2,
		0x2,
		0x34b,
		0x34c,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x34c,
		0x34d,
		0x5,
		0x6c,
		0x37,
		0x2,
		0x34d,
		0x34f,
		0x3,
		0x2,
		0x2,
		0x2,
		0x34e,
		0x345,
		0x3,
		0x2,
		0x2,
		0x2,
		0x34f,
		0x350,
		0x3,
		0x2,
		0x2,
		0x2,
		0x350,
		0x34e,
		0x3,
		0x2,
		0x2,
		0x2,
		0x350,
		0x351,
		0x3,
		0x2,
		0x2,
		0x2,
		0x351,
		0x71,
		0x3,
		0x2,
		0x2,
		0x2,
		0x352,
		0x35c,
		0x5,
		0x6c,
		0x37,
		0x2,
		0x353,
		0x354,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x354,
		0x355,
		0x7,
		0x13,
		0x2,
		0x2,
		0x355,
		0x356,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x356,
		0x357,
		0x7,
		0x34,
		0x2,
		0x2,
		0x357,
		0x358,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x358,
		0x359,
		0x7,
		0x13,
		0x2,
		0x2,
		0x359,
		0x35a,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x35a,
		0x35b,
		0x5,
		0x6c,
		0x37,
		0x2,
		0x35b,
		0x35d,
		0x3,
		0x2,
		0x2,
		0x2,
		0x35c,
		0x353,
		0x3,
		0x2,
		0x2,
		0x2,
		0x35d,
		0x35e,
		0x3,
		0x2,
		0x2,
		0x2,
		0x35e,
		0x35c,
		0x3,
		0x2,
		0x2,
		0x2,
		0x35e,
		0x35f,
		0x3,
		0x2,
		0x2,
		0x2,
		0x35f,
		0x73,
		0x3,
		0x2,
		0x2,
		0x2,
		0x360,
		0x361,
		0x7,
		0x4,
		0x2,
		0x2,
		0x361,
		0x362,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x362,
		0x363,
		0x5,
		0x42,
		0x22,
		0x2,
		0x363,
		0x364,
		0x7,
		0x6,
		0x2,
		0x2,
		0x364,
		0x75,
		0x3,
		0x2,
		0x2,
		0x2,
		0x365,
		0x36a,
		0x9,
		0x7,
		0x2,
		0x2,
		0x366,
		0x369,
		0x5,
		0x5a,
		0x2e,
		0x2,
		0x367,
		0x369,
		0x5,
		0x60,
		0x31,
		0x2,
		0x368,
		0x366,
		0x3,
		0x2,
		0x2,
		0x2,
		0x368,
		0x367,
		0x3,
		0x2,
		0x2,
		0x2,
		0x369,
		0x36c,
		0x3,
		0x2,
		0x2,
		0x2,
		0x36a,
		0x368,
		0x3,
		0x2,
		0x2,
		0x2,
		0x36a,
		0x36b,
		0x3,
		0x2,
		0x2,
		0x2,
		0x36b,
		0x36d,
		0x3,
		0x2,
		0x2,
		0x2,
		0x36c,
		0x36a,
		0x3,
		0x2,
		0x2,
		0x2,
		0x36d,
		0x36e,
		0x7,
		0x6,
		0x2,
		0x2,
		0x36e,
		0x77,
		0x3,
		0x2,
		0x2,
		0x2,
		0x36f,
		0x370,
		0x7,
		0x3e,
		0x2,
		0x2,
		0x370,
		0x371,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x371,
		0x372,
		0x7,
		0x3d,
		0x2,
		0x2,
		0x372,
		0x373,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x373,
		0x374,
		0x7,
		0x6,
		0x2,
		0x2,
		0x374,
		0x375,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x375,
		0x79,
		0x3,
		0x2,
		0x2,
		0x2,
		0x376,
		0x377,
		0x7,
		0x38,
		0x2,
		0x2,
		0x377,
		0x378,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x378,
		0x379,
		0x5,
		0x7c,
		0x3f,
		0x2,
		0x379,
		0x37a,
		0x7,
		0x6,
		0x2,
		0x2,
		0x37a,
		0x37b,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x37b,
		0x7b,
		0x3,
		0x2,
		0x2,
		0x2,
		0x37c,
		0x387,
		0x5,
		0x7e,
		0x40,
		0x2,
		0x37d,
		0x37e,
		0x7,
		0x13,
		0x2,
		0x2,
		0x37e,
		0x37f,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x37f,
		0x380,
		0x9,
		0x6,
		0x2,
		0x2,
		0x380,
		0x381,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x381,
		0x382,
		0x7,
		0x13,
		0x2,
		0x2,
		0x382,
		0x383,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x383,
		0x384,
		0x5,
		0x7e,
		0x40,
		0x2,
		0x384,
		0x386,
		0x3,
		0x2,
		0x2,
		0x2,
		0x385,
		0x37d,
		0x3,
		0x2,
		0x2,
		0x2,
		0x386,
		0x389,
		0x3,
		0x2,
		0x2,
		0x2,
		0x387,
		0x385,
		0x3,
		0x2,
		0x2,
		0x2,
		0x387,
		0x388,
		0x3,
		0x2,
		0x2,
		0x2,
		0x388,
		0x7d,
		0x3,
		0x2,
		0x2,
		0x2,
		0x389,
		0x387,
		0x3,
		0x2,
		0x2,
		0x2,
		0x38a,
		0x396,
		0x5,
		0x80,
		0x41,
		0x2,
		0x38b,
		0x38c,
		0x7,
		0x9,
		0x2,
		0x2,
		0x38c,
		0x38d,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x38d,
		0x38e,
		0x5,
		0x80,
		0x41,
		0x2,
		0x38e,
		0x395,
		0x3,
		0x2,
		0x2,
		0x2,
		0x38f,
		0x390,
		0x7,
		0xf,
		0x2,
		0x2,
		0x390,
		0x391,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x391,
		0x392,
		0x5,
		0x52,
		0x2a,
		0x2,
		0x392,
		0x393,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x393,
		0x395,
		0x3,
		0x2,
		0x2,
		0x2,
		0x394,
		0x38b,
		0x3,
		0x2,
		0x2,
		0x2,
		0x394,
		0x38f,
		0x3,
		0x2,
		0x2,
		0x2,
		0x395,
		0x398,
		0x3,
		0x2,
		0x2,
		0x2,
		0x396,
		0x394,
		0x3,
		0x2,
		0x2,
		0x2,
		0x396,
		0x397,
		0x3,
		0x2,
		0x2,
		0x2,
		0x397,
		0x7f,
		0x3,
		0x2,
		0x2,
		0x2,
		0x398,
		0x396,
		0x3,
		0x2,
		0x2,
		0x2,
		0x399,
		0x39a,
		0x5,
		0x52,
		0x2a,
		0x2,
		0x39a,
		0x39b,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x39b,
		0x3ac,
		0x3,
		0x2,
		0x2,
		0x2,
		0x39c,
		0x39d,
		0x5,
		0x56,
		0x2c,
		0x2,
		0x39d,
		0x39e,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x39e,
		0x3ac,
		0x3,
		0x2,
		0x2,
		0x2,
		0x39f,
		0x3a0,
		0x5,
		0x58,
		0x2d,
		0x2,
		0x3a0,
		0x3a1,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x3a1,
		0x3ac,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3a2,
		0x3a3,
		0x5,
		0x54,
		0x2b,
		0x2,
		0x3a3,
		0x3a4,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x3a4,
		0x3ac,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3a5,
		0x3a6,
		0x7,
		0x4,
		0x2,
		0x2,
		0x3a6,
		0x3a7,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x3a7,
		0x3a8,
		0x5,
		0x7c,
		0x3f,
		0x2,
		0x3a8,
		0x3a9,
		0x7,
		0x6,
		0x2,
		0x2,
		0x3a9,
		0x3aa,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x3aa,
		0x3ac,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3ab,
		0x399,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3ab,
		0x39c,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3ab,
		0x39f,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3ab,
		0x3a2,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3ab,
		0x3a5,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3ac,
		0x81,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3ad,
		0x3ae,
		0x7,
		0x32,
		0x2,
		0x2,
		0x3ae,
		0x3af,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x3af,
		0x3b0,
		0x7,
		0x7,
		0x2,
		0x2,
		0x3b0,
		0x3b2,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x3b1,
		0x3b3,
		0x5,
		0x84,
		0x43,
		0x2,
		0x3b2,
		0x3b1,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3b2,
		0x3b3,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3b3,
		0x3bb,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3b4,
		0x3b5,
		0x7,
		0x3,
		0x2,
		0x2,
		0x3b5,
		0x3b7,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x3b6,
		0x3b8,
		0x5,
		0x84,
		0x43,
		0x2,
		0x3b7,
		0x3b6,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3b7,
		0x3b8,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3b8,
		0x3ba,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3b9,
		0x3b4,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3ba,
		0x3bd,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3bb,
		0x3b9,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3bb,
		0x3bc,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3bc,
		0x3be,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3bd,
		0x3bb,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3be,
		0x3bf,
		0x7,
		0x8,
		0x2,
		0x2,
		0x3bf,
		0x3c0,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x3c0,
		0x83,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3c1,
		0x3c2,
		0x5,
		0x3c,
		0x1f,
		0x2,
		0x3c2,
		0x3c3,
		0x7,
		0x5,
		0x2,
		0x2,
		0x3c3,
		0x3c4,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x3c4,
		0x3c5,
		0x5,
		0x48,
		0x25,
		0x2,
		0x3c5,
		0x3cc,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3c6,
		0x3c7,
		0x5,
		0x3c,
		0x1f,
		0x2,
		0x3c7,
		0x3c8,
		0x7,
		0x5,
		0x2,
		0x2,
		0x3c8,
		0x3c9,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x3c9,
		0x3ca,
		0x5,
		0x46,
		0x24,
		0x2,
		0x3ca,
		0x3cc,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3cb,
		0x3c1,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3cb,
		0x3c6,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3cc,
		0x85,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3cd,
		0x3ce,
		0x7,
		0x35,
		0x2,
		0x2,
		0x3ce,
		0x3cf,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x3cf,
		0x3d0,
		0x7,
		0x13,
		0x2,
		0x2,
		0x3d0,
		0x3d1,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x3d1,
		0x3d2,
		0x5,
		0x9c,
		0x4f,
		0x2,
		0x3d2,
		0x3d3,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x3d3,
		0x3d4,
		0x7,
		0x7,
		0x2,
		0x2,
		0x3d4,
		0x3d5,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x3d5,
		0x3d6,
		0x5,
		0x88,
		0x45,
		0x2,
		0x3d6,
		0x3d7,
		0x7,
		0x8,
		0x2,
		0x2,
		0x3d7,
		0x3d8,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x3d8,
		0x87,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3d9,
		0x3da,
		0x5,
		0x8a,
		0x46,
		0x2,
		0x3da,
		0x3db,
		0x7,
		0x7,
		0x2,
		0x2,
		0x3db,
		0x3dd,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x3dc,
		0x3de,
		0x5,
		0x40,
		0x21,
		0x2,
		0x3dd,
		0x3dc,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3dd,
		0x3de,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3de,
		0x3df,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3df,
		0x3e0,
		0x7,
		0x8,
		0x2,
		0x2,
		0x3e0,
		0x3e1,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x3e1,
		0x3e3,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3e2,
		0x3d9,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3e3,
		0x3e6,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3e4,
		0x3e2,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3e4,
		0x3e5,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3e5,
		0x89,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3e6,
		0x3e4,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3e7,
		0x3e8,
		0x9,
		0x8,
		0x2,
		0x2,
		0x3e8,
		0x3f0,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x3e9,
		0x3ea,
		0x7,
		0x2a,
		0x2,
		0x2,
		0x3ea,
		0x3eb,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x3eb,
		0x3ec,
		0x9,
		0x8,
		0x2,
		0x2,
		0x3ec,
		0x3ed,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x3ed,
		0x3ef,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3ee,
		0x3e9,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3ef,
		0x3f2,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3f0,
		0x3ee,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3f0,
		0x3f1,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3f1,
		0x8b,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3f2,
		0x3f0,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3f3,
		0x3f4,
		0x7,
		0x39,
		0x2,
		0x2,
		0x3f4,
		0x3f5,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x3f5,
		0x3f6,
		0x7,
		0x7,
		0x2,
		0x2,
		0x3f6,
		0x3f8,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x3f7,
		0x3f9,
		0x5,
		0x40,
		0x21,
		0x2,
		0x3f8,
		0x3f7,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3f8,
		0x3f9,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3f9,
		0x3fa,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3fa,
		0x3fb,
		0x7,
		0x8,
		0x2,
		0x2,
		0x3fb,
		0x3fc,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x3fc,
		0x8d,
		0x3,
		0x2,
		0x2,
		0x2,
		0x3fd,
		0x3fe,
		0x7,
		0x3a,
		0x2,
		0x2,
		0x3fe,
		0x3ff,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x3ff,
		0x400,
		0x5,
		0x9c,
		0x4f,
		0x2,
		0x400,
		0x401,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x401,
		0x402,
		0x7,
		0x7,
		0x2,
		0x2,
		0x402,
		0x404,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x403,
		0x405,
		0x5,
		0x40,
		0x21,
		0x2,
		0x404,
		0x403,
		0x3,
		0x2,
		0x2,
		0x2,
		0x404,
		0x405,
		0x3,
		0x2,
		0x2,
		0x2,
		0x405,
		0x406,
		0x3,
		0x2,
		0x2,
		0x2,
		0x406,
		0x407,
		0x7,
		0x8,
		0x2,
		0x2,
		0x407,
		0x408,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x408,
		0x8f,
		0x3,
		0x2,
		0x2,
		0x2,
		0x409,
		0x40a,
		0x7,
		0x3b,
		0x2,
		0x2,
		0x40a,
		0x40b,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x40b,
		0x40c,
		0x5,
		0x92,
		0x4a,
		0x2,
		0x40c,
		0x40d,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x40d,
		0x40e,
		0x7,
		0x7,
		0x2,
		0x2,
		0x40e,
		0x412,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x40f,
		0x411,
		0x5,
		0x96,
		0x4c,
		0x2,
		0x410,
		0x40f,
		0x3,
		0x2,
		0x2,
		0x2,
		0x411,
		0x414,
		0x3,
		0x2,
		0x2,
		0x2,
		0x412,
		0x410,
		0x3,
		0x2,
		0x2,
		0x2,
		0x412,
		0x413,
		0x3,
		0x2,
		0x2,
		0x2,
		0x413,
		0x415,
		0x3,
		0x2,
		0x2,
		0x2,
		0x414,
		0x412,
		0x3,
		0x2,
		0x2,
		0x2,
		0x415,
		0x416,
		0x7,
		0x8,
		0x2,
		0x2,
		0x416,
		0x417,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x417,
		0x91,
		0x3,
		0x2,
		0x2,
		0x2,
		0x418,
		0x420,
		0x5,
		0x94,
		0x4b,
		0x2,
		0x419,
		0x41a,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x41a,
		0x41b,
		0x7,
		0x2a,
		0x2,
		0x2,
		0x41b,
		0x41c,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x41c,
		0x41d,
		0x5,
		0x94,
		0x4b,
		0x2,
		0x41d,
		0x41f,
		0x3,
		0x2,
		0x2,
		0x2,
		0x41e,
		0x419,
		0x3,
		0x2,
		0x2,
		0x2,
		0x41f,
		0x422,
		0x3,
		0x2,
		0x2,
		0x2,
		0x420,
		0x41e,
		0x3,
		0x2,
		0x2,
		0x2,
		0x420,
		0x421,
		0x3,
		0x2,
		0x2,
		0x2,
		0x421,
		0x93,
		0x3,
		0x2,
		0x2,
		0x2,
		0x422,
		0x420,
		0x3,
		0x2,
		0x2,
		0x2,
		0x423,
		0x42e,
		0x7,
		0x2e,
		0x2,
		0x2,
		0x424,
		0x42a,
		0x5,
		0x9c,
		0x4f,
		0x2,
		0x425,
		0x426,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x426,
		0x427,
		0x5,
		0x9c,
		0x4f,
		0x2,
		0x427,
		0x429,
		0x3,
		0x2,
		0x2,
		0x2,
		0x428,
		0x425,
		0x3,
		0x2,
		0x2,
		0x2,
		0x429,
		0x42c,
		0x3,
		0x2,
		0x2,
		0x2,
		0x42a,
		0x428,
		0x3,
		0x2,
		0x2,
		0x2,
		0x42a,
		0x42b,
		0x3,
		0x2,
		0x2,
		0x2,
		0x42b,
		0x42e,
		0x3,
		0x2,
		0x2,
		0x2,
		0x42c,
		0x42a,
		0x3,
		0x2,
		0x2,
		0x2,
		0x42d,
		0x423,
		0x3,
		0x2,
		0x2,
		0x2,
		0x42d,
		0x424,
		0x3,
		0x2,
		0x2,
		0x2,
		0x42e,
		0x95,
		0x3,
		0x2,
		0x2,
		0x2,
		0x42f,
		0x430,
		0x5,
		0x98,
		0x4d,
		0x2,
		0x430,
		0x431,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x431,
		0x432,
		0x7,
		0x7,
		0x2,
		0x2,
		0x432,
		0x434,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x433,
		0x435,
		0x5,
		0x9a,
		0x4e,
		0x2,
		0x434,
		0x433,
		0x3,
		0x2,
		0x2,
		0x2,
		0x434,
		0x435,
		0x3,
		0x2,
		0x2,
		0x2,
		0x435,
		0x43e,
		0x3,
		0x2,
		0x2,
		0x2,
		0x436,
		0x437,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x437,
		0x438,
		0x7,
		0x3,
		0x2,
		0x2,
		0x438,
		0x43a,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x439,
		0x43b,
		0x5,
		0x9a,
		0x4e,
		0x2,
		0x43a,
		0x439,
		0x3,
		0x2,
		0x2,
		0x2,
		0x43a,
		0x43b,
		0x3,
		0x2,
		0x2,
		0x2,
		0x43b,
		0x43d,
		0x3,
		0x2,
		0x2,
		0x2,
		0x43c,
		0x436,
		0x3,
		0x2,
		0x2,
		0x2,
		0x43d,
		0x440,
		0x3,
		0x2,
		0x2,
		0x2,
		0x43e,
		0x43c,
		0x3,
		0x2,
		0x2,
		0x2,
		0x43e,
		0x43f,
		0x3,
		0x2,
		0x2,
		0x2,
		0x43f,
		0x441,
		0x3,
		0x2,
		0x2,
		0x2,
		0x440,
		0x43e,
		0x3,
		0x2,
		0x2,
		0x2,
		0x441,
		0x442,
		0x7,
		0x8,
		0x2,
		0x2,
		0x442,
		0x443,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x443,
		0x97,
		0x3,
		0x2,
		0x2,
		0x2,
		0x444,
		0x445,
		0x5,
		0x5e,
		0x30,
		0x2,
		0x445,
		0x99,
		0x3,
		0x2,
		0x2,
		0x2,
		0x446,
		0x447,
		0x5,
		0x9c,
		0x4f,
		0x2,
		0x447,
		0x448,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x448,
		0x449,
		0x7,
		0x5,
		0x2,
		0x2,
		0x449,
		0x44a,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x44a,
		0x450,
		0x5,
		0x52,
		0x2a,
		0x2,
		0x44b,
		0x44c,
		0x5,
		0x9e,
		0x50,
		0x2,
		0x44c,
		0x44d,
		0x5,
		0x52,
		0x2a,
		0x2,
		0x44d,
		0x44f,
		0x3,
		0x2,
		0x2,
		0x2,
		0x44e,
		0x44b,
		0x3,
		0x2,
		0x2,
		0x2,
		0x44f,
		0x452,
		0x3,
		0x2,
		0x2,
		0x2,
		0x450,
		0x44e,
		0x3,
		0x2,
		0x2,
		0x2,
		0x450,
		0x451,
		0x3,
		0x2,
		0x2,
		0x2,
		0x451,
		0x9b,
		0x3,
		0x2,
		0x2,
		0x2,
		0x452,
		0x450,
		0x3,
		0x2,
		0x2,
		0x2,
		0x453,
		0x454,
		0x9,
		0x9,
		0x2,
		0x2,
		0x454,
		0x9d,
		0x3,
		0x2,
		0x2,
		0x2,
		0x455,
		0x457,
		0x9,
		0xa,
		0x2,
		0x2,
		0x456,
		0x455,
		0x3,
		0x2,
		0x2,
		0x2,
		0x457,
		0x45a,
		0x3,
		0x2,
		0x2,
		0x2,
		0x458,
		0x456,
		0x3,
		0x2,
		0x2,
		0x2,
		0x458,
		0x459,
		0x3,
		0x2,
		0x2,
		0x2,
		0x459,
		0x9f,
		0x3,
		0x2,
		0x2,
		0x2,
		0x45a,
		0x458,
		0x3,
		0x2,
		0x2,
		0x2,
		0x6c,
		0xa5,
		0xaa,
		0xb1,
		0xb6,
		0xbd,
		0xc2,
		0xc9,
		0xce,
		0xdf,
		0xfb,
		0x102,
		0x10e,
		0x113,
		0x124,
		0x127,
		0x12c,
		0x137,
		0x141,
		0x144,
		0x14f,
		0x15a,
		0x15f,
		0x164,
		0x168,
		0x179,
		0x184,
		0x18f,
		0x193,
		0x19a,
		0x19c,
		0x1a4,
		0x1a6,
		0x1a8,
		0x1ab,
		0x1b1,
		0x1b8,
		0x1c2,
		0x1ca,
		0x1ce,
		0x1d4,
		0x1d8,
		0x1e6,
		0x1eb,
		0x1f9,
		0x203,
		0x20e,
		0x214,
		0x21c,
		0x222,
		0x227,
		0x22d,
		0x235,
		0x239,
		0x241,
		0x248,
		0x252,
		0x254,
		0x258,
		0x25d,
		0x27a,
		0x28c,
		0x291,
		0x296,
		0x29b,
		0x2c0,
		0x2c2,
		0x2cc,
		0x2ce,
		0x2d8,
		0x2da,
		0x2e0,
		0x2e7,
		0x2ed,
		0x2fc,
		0x309,
		0x30b,
		0x31b,
		0x322,
		0x332,
		0x33c,
		0x350,
		0x35e,
		0x368,
		0x36a,
		0x387,
		0x394,
		0x396,
		0x3ab,
		0x3b2,
		0x3b7,
		0x3bb,
		0x3cb,
		0x3dd,
		0x3e4,
		0x3f0,
		0x3f8,
		0x404,
		0x412,
		0x420,
		0x42a,
		0x42d,
		0x434,
		0x43a,
		0x43e,
		0x450,
		0x458,
	};

	atn::ATNDeserializer deserializer;
	_atn = deserializer.deserialize(_serializedATN);

	size_t count = _atn.getNumberOfDecisions();
	_decisionToDFA.reserve(count);
	for (size_t i = 0; i < count; i++)
	{
		_decisionToDFA.emplace_back(_atn.getDecisionState(i), i);
	}
}

css3Parser::Initializer css3Parser::_init;
