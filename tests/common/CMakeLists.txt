quassel_add_test(AboutDataTest
    LIBRARIES
        Quassel::UiSupport
)

quassel_add_test(ExpressionMatchTest)

quassel_add_test(FuncHelpersTest)

quassel_add_test(IrcDecoderTest)

quassel_add_test(IrcEncoderTest)

quassel_add_test(SerializersTest
    LIBRARIES
        Quassel::Test::Util
)

quassel_add_test(SignalProxyTest
    LIBRARIES
        Quassel::Test::Util
)

quassel_add_test(UiSupportRegexTest
    LIBRARIES
        Quassel::UiSupport
)

quassel_add_test(TypesTest)

quassel_add_test(UtilTest)
